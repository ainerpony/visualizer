#include <vector>
#include <complex>
#include <iostream>
#include <mutex>
#include <algorithm>
#include <string>
#include <filesystem>
#include <random>

#include <cstdio>
#include <math.h>
#include <stdlib.h>
#include <cstring>

#include "ring_buffer.h"
#if defined(_WIN32)
    #include "win_titlebar.h"
#endif
#include "load_cover.h"

#include "raylib.h"
#include "rlgl.h"
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#include "style_dark.h"

#include "tinyfiledialogs.h"

#define FFT_SIZE (1<<12)
#define HOP_SIZE 480

std::vector<std::complex<float>> fft_buffer;
std::vector<std::complex<float>> fft_output(FFT_SIZE);
Ring_Buffer ring_buffer; // Intermediate buffer for storing audio data
std::mutex mtx;

void callback(void *bufferData, unsigned int frames);
void fft(std::vector<std::complex<float>> & out);
float map_range(float in, float from_min, float from_max, float to_min, float to_max);
float get_freq_amp(float freq_low, float freq_heigh, AudioStream stream, const std::vector<std::complex<float>> &fft_output);
void update_fft_buffer(std::vector<std::complex<float>> & fft_output);
void event_drag_window();
void load_and_update_cover(const char *filePath, Shader &shader, Image &img_cover, Texture &cover, Texture &cover_bg, int ScreenHeight);
void update_cover_frame(Texture &cover_frame, const Texture &cover);

float interp_to(float current, const float &target, const float &speed);
float interp_to_2(float current, const bool &is_target1, float target1, float target2, const float &speed);
float inter_to_ease_in(float current, const float &start, float target, const float &speed);

void add_bloom_effect(RenderTexture2D &output, float bloomStrength, Shader blur, Shader comp, Shader ext_bright);

bool reload_music(Music& music, Texture2D& cover, Texture2D& cover_bg, const char *filePath);
// Pause or resume based on the current music stream state
void pause_or_resume_music(Music &music, bool &is_paused);

void draw_triangle_rounded(Shader rounded_triangle, Vector2 triangle_posi, Vector2 triangle_size, float radius, Color color, bool flip=false);

int gui_draw_rounded_slider_bar(Rectangle bounds, const char *textLeft, const char *textRight, float *value, float minValue, float maxValue, Color color, bool is_handdle_logic=false);

void load_cover_from_file(Texture &cover, Texture &cover_bg, const char *filePath);

void *load_resource(const char *file_path, size_t *size);
void free_resource(void *data);

int main(int argc, char** argv)
{
    // int ScreenWidth = 1280*1.5;
    int current_monitor = GetCurrentMonitor();
    int ScreenWidth = 2048;
    int ScreenHeight = 720*1.5;
    int rect_count = 64;

    Vector2 last_window_size{(float)GetScreenWidth(), (float)GetScreenHeight()};
    Vector2 last_window_position = GetWindowPosition();

    rb_init(&ring_buffer, FFT_SIZE);
    // SetConfigFlags(FLAG_WINDOW_UNDECORATED);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(ScreenWidth, ScreenHeight, "FFT Analyzer");
    SetWindowState(FLAG_WINDOW_ALWAYS_RUN);
    ScreenWidth = GetMonitorWidth(current_monitor)*0.8;
    ScreenHeight = GetMonitorHeight(current_monitor)*0.8;
    SetWindowSize(ScreenWidth, ScreenHeight);
    SetWindowPosition(
        GetMonitorWidth(current_monitor)/2.0-(ScreenWidth/2.0), 
        GetMonitorHeight(current_monitor)/2.0-(ScreenHeight/2.0*1.03)
    );
    #if defined(_WIN32)
        SetTitleBarDarkMode(GetWindowHandle(), IsWindowsDarkMode());
    #endif
    InitAudioDevice();

    // Image icon = GenImageColor(1, 1, Color{45, 45, 45, 255});
    Image icon = LoadImage("favicon.png");
    SetWindowIcon(icon);
    UnloadImage(icon);

    Music music = {0}; music.looping = false;
    bool is_paused  = false;   // Indicate whether the audio was paused via shortcut
    bool is_shuffle = false;   // Enable shuffle play
    std::vector<bool> shuffed; // Mark the indices that have already been used in a round
    std::vector<std::string> play_list;
    int song_index = 0;

    bool is_prev_song_button_press = false;
    bool is_next_song_button_press = false;

    Image img_cover = GenImageColor(1, 1, BLANK);; // cover load from audio metadata
    Texture cover = LoadTextureFromImage(img_cover);
    SetTextureFilter(cover, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(cover, TEXTURE_WRAP_CLAMP);
    Texture cover_bg = LoadTextureFromImage(img_cover);
    Texture shadow = LoadTextureFromImage(img_cover);
    // SetTextureFilter(cover, TEXTURE_FILTER_BILINEAR);

    RenderTexture2D glow = LoadRenderTexture(ScreenWidth, ScreenHeight);
    SetTextureWrap(glow.texture, TEXTURE_WRAP_CLAMP);

    Image img_cover_frame = GenImageColor(1, 1, Color{255, 255, 255, (int)(0.2*255)});
    Texture cover_frame = LoadTextureFromImage(img_cover_frame);
    SetTextureFilter(cover_frame, TEXTURE_FILTER_BILINEAR);

    size_t dataSize = 0;
    const char *data = nullptr;

    data = (const char*)load_resource("./resources/shaders/glsl300/rounded_rect.fs", &dataSize);
    Shader shader_rounded_rect = LoadShaderFromMemory(0, data); // Rounded rectangle with white outline
    free_resource((void*)data);

    data = (const char*)load_resource("./resources/shaders/glsl300/spectrum_color.fs", &dataSize);
    Shader shader_spec = LoadShaderFromMemory(0, data);
    free_resource((void*)data);

    data = (const char*)load_resource("./resources/shaders/glsl300/glow.fs", &dataSize);
    Shader shader_glow = LoadShaderFromMemory(0, data);
    free_resource((void*)data);

    data = (const char*)load_resource("./resources/shaders/glsl300/rounded_triangle.fs", &dataSize);
    Shader shader_rounded_triangle = LoadShaderFromMemory(0, data);
    free_resource((void*)data);

    data = (const char*)load_resource("./resources/shaders/glsl300/rounded_rectangle.fs", &dataSize);
    Shader shader_rounded_rectangle = LoadShaderFromMemory(0, data);
    free_resource((void*)data);

    data = (const char*)load_resource("./resources/shaders/glsl300/bloom_blur.fs", &dataSize);
    Shader shader_bloom_blur = LoadShaderFromMemory(0, data);
    free_resource((void*)data);

    data = (const char*)load_resource("./resources/shaders/glsl300/bloom_composite.fs", &dataSize);
    Shader shader_bloom_comp = LoadShaderFromMemory(0, data);
    free_resource((void*)data);

    data = (const char*)load_resource("./resources/shaders/glsl300/bloom_bright.fs", &dataSize);
    Shader shader_ext_bright = LoadShaderFromMemory(0, data);
    free_resource((void*)data);

    GuiLoadStyleDark();
    data = (const char*)load_resource("./resources/fonts/Inter-28pt-Medium.ttf", &dataSize);
    Font font_inter = LoadFontFromMemory(".ttf", (unsigned char *)data, (int)dataSize, 64*2, nullptr, 0);
    free_resource((void*)data);
    GenTextureMipmaps(&font_inter.texture);
    SetTextureFilter(font_inter.texture, TEXTURE_FILTER_TRILINEAR);

    SetTargetFPS(60);
    std::cout << "\033[?25l";

    if (argc > 1) {
        Music droppedFile = LoadMusicStream(argv[1]);

        if (droppedFile.ctxData != nullptr) {
            if (music.ctxData != nullptr) {
                DetachAudioStreamProcessor(music.stream, callback);
                UnloadMusicStream(music);
            }

            load_cover_from_file(cover, cover_bg, argv[1]);

            music = droppedFile; music.looping = false;
            PlayMusicStream(music);
            AttachAudioStreamProcessor(music.stream, callback);

            SetWindowTitle(argv[1]);
        } else {
            TraceLog(LOG_WARNING, "MUSIC: Can't load music from file.");
        }
    }

    while (!WindowShouldClose())
    {
        // Event: file drop
        if (IsFileDropped()) {
            FilePathList droppedFiles = LoadDroppedFiles();
            Music file = {0};

            std::vector<std::string> new_play_list;

            for (int i=0; i < droppedFiles.count; ++i) {
                const char *filePath = droppedFiles.paths[i];

                if (IsPathFile(filePath)) {
                    file = LoadMusicStream(filePath);
                    if (IsMusicValid(file)) {
                        new_play_list.push_back(filePath);
                        UnloadMusicStream(file);
                        std::cout << "[INFO]: [FILEIO]: Load Music File: " << filePath << std::endl;
                    }
                }
                // Retrieve audio files from the folder; subfolders will not be included.
                else if (IsPathDirectory(filePath)) {
                    std::cout << "[INFO]: [FILEIO]: Load path: " << filePath << std::endl;
                    FilePathList directoryFiles = LoadDirectoryFiles(filePath);
                    for (int j = 0; j < directoryFiles.count; ++j) {
                        const char *dirFilePath = directoryFiles.paths[j];
                        std::cout << "[INFO]: [FILEIO]: Load path: " << dirFilePath << std::endl;

                        if (IsPathFile(dirFilePath)) {
                            file = LoadMusicStream(dirFilePath);

                            if (IsMusicValid(file)) {
                                new_play_list.push_back(dirFilePath);
                                UnloadMusicStream(file);
                                std::cout << "[INFO]: [FILEIO]: Load Music File: " << dirFilePath << std::endl;
                            }
                        }
                    }
                    UnloadDirectoryFiles(directoryFiles);
                }
            }

            std::sort(new_play_list.begin(), new_play_list.end());

            if (new_play_list.size() >= 1) {
                play_list.clear(); song_index = 0;
                play_list = new_play_list; shuffed.clear(); shuffed.resize(play_list.size());
                reload_music(music, cover, cover_bg, play_list.at(song_index).c_str());
                is_paused = false; // Prevent the automatic playback of the next track from failing while the manually pause state is true.
            }

            UnloadDroppedFiles(droppedFiles);
        }

        // Event: Auto update title bar color on Windows
        #if defined(_WIN32)
        IsWindowsDarkMode()? SetTitleBarDarkMode(GetWindowHandle(), true): SetTitleBarDarkMode(GetWindowHandle(), false);
        #endif

        // Event: pause and resume music stream
        if (music.ctxData != nullptr) {
            UpdateMusicStream(music);
            update_fft_buffer(fft_output);

            if (IsKeyReleased(KEY_SPACE)) {
                if (IsMusicStreamPlaying(music)) {
                    PauseMusicStream(music);
                    is_paused = true;
                } else {
                    ResumeMusicStream(music);
                    is_paused = false;
                }
            }

            // Event: Skip Forward/Back
            if (IsKeyPressed(KEY_LEFT) && !(IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL))) {
                float to_time = GetMusicTimePlayed(music)-5.0f;
                if (to_time < 0.0f) to_time = 0.0f;
                SeekMusicStream(music, to_time);
            }
            if (IsKeyPressed(KEY_RIGHT) && !(IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL))) {
                float to_time = GetMusicTimePlayed(music)+5.0f;
                if (to_time > GetMusicTimeLength(music)) to_time = GetMusicTimeLength(music);
                SeekMusicStream(music, to_time);
            }

            // Event: Enable shuffle play
            if (IsKeyPressed(KEY_S)) {
                if (is_shuffle)
                    is_shuffle = false;
                else
                    is_shuffle = true;
            }

            // Gen random value for shuffle play
            // NOTE: An index that has been used will not appear again until the next round.
            auto get_random_index = [&shuffed, &play_list, song_index] () -> int {
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<int> distrib(0, play_list.size()-1);
                int random_index = distrib(gen);
                bool is_all_used = true;

                shuffed.at(song_index) = true;
                is_all_used = std::all_of(shuffed.begin(), shuffed.end(), [](bool val) {
                    return val == true;
                });
                if (is_all_used) {
                    std::fill(shuffed.begin(), shuffed.end(), false);
                    std::clog << "[INFO]: shuffed: Refresh all index flag to false" << std::endl;
                }
                // Prevent the same song from playing next/previous when the playlist contains few tracks
                if (play_list.size() > 1) {
                    shuffed.at(song_index) = true;
                }

                for (int i = 0; i < 100; ++i) {
                    if (!shuffed.at(random_index)) break;
                    random_index = distrib(gen);
                }
                shuffed.at(random_index) = true;
                return random_index;
            };

            // Event: auto play next music from playlist after current music finished
            if (!IsMusicStreamPlaying(music) && !is_paused) {
                song_index = ((is_shuffle)?(get_random_index()):(song_index + 1)) % play_list.size();
                reload_music(music, cover ,cover_bg, play_list.at(song_index).c_str());
                std::cout << "[INFO]: New song index: " << song_index << " isUsed: " << shuffed.at(song_index) << std::endl;
            }
            // Event: play next song through hot key
            if (IsKeyReleased(KEY_LEFT) && (IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL))) {
                song_index = ((is_shuffle)?(get_random_index()):(song_index - 1));
                if (song_index <= -1) song_index += play_list.size();
                song_index %= play_list.size();
                reload_music(music, cover ,cover_bg, play_list.at(song_index).c_str());
                std::cout << "[INFO]: New song index: " << song_index << " isUsed: " << shuffed.at(song_index) << std::endl;
            }
            if (IsKeyReleased(KEY_RIGHT) && (IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL))) {
                song_index = ((is_shuffle)?(get_random_index()):(song_index + 1)) % play_list.size();
                reload_music(music, cover ,cover_bg, play_list.at(song_index).c_str());
                std::cout << "[INFO]: New song index: " << song_index << " isUsed: " << shuffed.at(song_index) << std::endl;
            }
            // Event: play previous/next song through GUI
            if (is_prev_song_button_press) {
                song_index = (is_shuffle)?(get_random_index()):(song_index - 1);
                if (song_index <= -1) song_index += play_list.size();
                song_index %= play_list.size();
                reload_music(music, cover ,cover_bg, play_list.at(song_index).c_str());
                std::cout << "[INFO]: New song index: " << song_index << " isUsed: " << shuffed.at(song_index) << std::endl;
            }
            if (is_next_song_button_press) {
                song_index = ((is_shuffle)?(get_random_index()):(song_index + 1)) % play_list.size();
                reload_music(music, cover ,cover_bg, play_list.at(song_index).c_str());
                std::cout << "[INFO]: New song index: " << song_index << " isUsed: " << shuffed.at(song_index) << std::endl;
            }
        }

        // Event: file dialog
        bool open_file_dialog = (
            ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_O))
            || (!music.ctxData && !IsKeyDown(KEY_LEFT_ALT) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        );
        if (open_file_dialog) {
            const char *filterPatterns[] = { "*.wav", "*.mp3", "*.flac", "*.ogg" };
            char *filePath = nullptr;

            filePath = tinyfd_openFileDialog(
                "Select Audio Files",                               // window title
                "",                                                 // defualt file path, empty for current path
                sizeof(filterPatterns) / sizeof(filterPatterns[0]), // filter element size
                filterPatterns,                                     // allow file
                "*.wav, *.mp3, *.flac, *.ogg",                      // filter description
                1                                                   // mutil select (0 for disable)
            );

            if (filePath) {
                Music musicFile = {0};
                std::vector<std::string> new_play_list;
                char *path = strtok(filePath, "|");

                if (IsPathFile(path)) {
                    while (path != nullptr) {
                        musicFile = LoadMusicStream(path);
                        if (IsMusicValid(musicFile)) {
                            new_play_list.push_back(path);
                            UnloadMusicStream(musicFile);
                            std::cout << "[INFO]: [FILEIO]: Load Music File: " << path << std::endl;
                        }
                        path = strtok(nullptr, "|");;
                    }
                }

                std::sort(new_play_list.begin(), new_play_list.end());

                if (new_play_list.size() >= 1) {
                    play_list.clear(); song_index = 0;
                    play_list = new_play_list; shuffed.clear(); shuffed.resize(play_list.size());
                    reload_music(music, cover, cover_bg, play_list.at(song_index).c_str());
                    is_paused = false; // Prevent the automatic playback of the next track from failing while the manually pause state is true.
                }
            }
        }

        // Event: reload shader file
        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_R)) {
            if (shader_spec.id != 0) {
                UnloadShader(shader_spec);
            }
            if (shader_rounded_rect.id != 0) {
                UnloadShader(shader_rounded_rect);
            }
            if (shader_glow.id != 0) {
                UnloadShader(shader_glow);
            }

            shader_rounded_rect = LoadShader(0, "rounded_rect.fs");
            shader_spec = LoadShader(0, "spectrum_color.fs");
            shader_glow = LoadShader(0, "glow.fs");
        }

        // Event: full-screen
        if (IsKeyPressed(KEY_F)) {
            if (IsWindowState(FLAG_WINDOW_UNDECORATED)) {
                ClearWindowState(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TOPMOST);

                SetWindowPosition(last_window_position.x, last_window_position.y);
                SetWindowSize(last_window_size.x, last_window_size.y);
            } else {
                last_window_size.x = GetScreenWidth();
                last_window_size.y = GetScreenHeight();
                last_window_position = GetWindowPosition();

                SetWindowState(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TOPMOST);
                SetWindowPosition(0, 0);
                SetWindowSize(GetMonitorWidth(current_monitor), GetMonitorHeight(current_monitor)+1);
            }
        }
        if (IsWindowState(FLAG_WINDOW_UNDECORATED) && IsWindowFocused()) {
            SetWindowState(FLAG_WINDOW_TOPMOST);
        } else {
            ClearWindowState(FLAG_WINDOW_TOPMOST);
        }

        // Event: window resize
        if (IsWindowResized()) {
            ScreenWidth = GetScreenWidth();
            ScreenHeight = GetScreenHeight();

            float u_resolution[] = {(float)ScreenWidth, (float)ScreenHeight};
            SetShaderValue(shader_spec, GetShaderLocation(shader_spec, "u_resolution"), &u_resolution, SHADER_UNIFORM_VEC2);
            SetShaderValue(shader_glow, GetShaderLocation(shader_glow, "u_resolution"), &u_resolution, SHADER_UNIFORM_VEC2);

            // Update render texture
            UnloadRenderTexture(glow);
            glow = LoadRenderTexture(ScreenWidth, ScreenHeight);
            SetTextureWrap(glow.texture, TEXTURE_WRAP_CLAMP);
        }

        // Event: Hide idle cursor
        static float cursor_idle_time = 0.0f;
        if (GetMouseDelta().x == 0.0f && GetMouseDelta().y == 0.0f) {
            cursor_idle_time += GetFrameTime();
            if (cursor_idle_time >= 1.0f && IsMusicValid(music) && IsMusicStreamPlaying(music)) HideCursor();
        } else {
            cursor_idle_time = 0.0f;
            ShowCursor();
        }

        event_drag_window();
        std::printf("FPS: %-6d Song: %d/%-4zu  isPaused: %s  isShuffle: %s  Time: %.2fs\r", GetFPS(), (play_list.size())?song_index+1:0, play_list.size(), (is_paused)?"yes":"no ", (is_shuffle)?"yes":"no ", GetTime());

        BeginDrawing();
            ScreenWidth = GetScreenWidth();
            ScreenHeight = GetScreenHeight();

            Vector2 sc_center = {ScreenWidth/2.0f, ScreenHeight/2.0f};
            float scr_aspect_ratio = (float)GetScreenWidth()/GetScreenHeight();
            float cover_aspect_ratio = (float)cover.width/cover.height;

            ClearBackground(CLITERAL(Color){ 32, 32, 32, 255 });

            // Draw Background
            Rectangle src_bg{0.0f, 0.0f, (float)cover_bg.width, (float)cover_bg.height};
            Rectangle dest_bg{
                sc_center.x, sc_center.y,
                ((scr_aspect_ratio)>(cover_aspect_ratio))?(GetScreenWidth()):(cover_bg.width*((float)GetScreenHeight()/cover_bg.height)), 
                ((scr_aspect_ratio)>(cover_aspect_ratio))?(cover_bg.height*((float)GetScreenWidth()/cover_bg.width)):(GetScreenHeight())
            };
            float bg_brightness = 0.45f;
            DrawTexturePro(
                cover_bg, 
                src_bg,
                dest_bg,
                Vector2{dest_bg.width/2.0f, dest_bg.height/2.0f},
                0.0f, 
                CLITERAL(Color){ static_cast<unsigned char>(255*bg_brightness), static_cast<unsigned char>(255*bg_brightness), static_cast<unsigned char>(255*bg_brightness), 255 }
            );

            if (music.ctxData == nullptr) {
                std::string prompt = "Drop Music File into or Click the Window";
                DrawText(
                    prompt.c_str(), 
                    (ScreenWidth/2.0f)-(40*(prompt.size()/4)), ScreenHeight/2.0f, 
                    40, 
                    GRAY
                );
            } else {
                static std::vector<float> last_spectrum_height(rect_count, 0.0f);
                if (last_spectrum_height.size() != rect_count) {
                    last_spectrum_height.resize(rect_count);
                    last_spectrum_height.clear();
                }

                // Draw spectrum
                BeginTextureMode(glow);
                ClearBackground(BLANK);
                for (int i = 0; i < rect_count; ++i) {
                    float freq = 50*pow(2, 0.902*map_range(i, 0, rect_count, 0, 9));
                    float freq_range = std::min(freq*0.25, 800.0);
                    float amp = get_freq_amp(freq-freq_range, freq+freq_range, music.stream, fft_output)/std::max(2.0f*0.6f, 2.0f*(i+1)/(float)rect_count);
                    float rect_height = (0.6*GetScreenHeight())*amp;
                    rect_height = interp_to(last_spectrum_height.at(i), rect_height, 32.0f*map_range((i/float(rect_count)), 0.0f, 1.0f, 1.0f, 5.0f/3.2f));
                    last_spectrum_height.at(i) = rect_height;
                    float rect_width = int(((float)ScreenWidth / rect_count)*0.2f);

                    // Shader mode
                    BeginShaderMode(shader_spec);

                    Vector2 rectSize { rect_width, rect_height };
                    float radius = 0.5*rect_width;

                    int sizeLoc = GetShaderLocation(shader_spec, "rectSize");
                    int radiusLoc = GetShaderLocation(shader_spec, "radius");

                    SetShaderValue(shader_spec, sizeLoc, &rectSize, SHADER_UNIFORM_VEC2);
                    SetShaderValue(shader_spec, radiusLoc, &radius, SHADER_UNIFORM_FLOAT);

                    Texture2D texture_rect = cover_bg;
                    Vector2 rect_position = {((float)ScreenWidth / rect_count)*i+0.5f*(((float)ScreenWidth / rect_count)), (float)ScreenHeight};
                    DrawTexturePro(
                        texture_rect, 
                        Rectangle{0.0f, 0.0f, (float)texture_rect.width, (float)texture_rect.height},
                        Rectangle{rect_position.x, rect_position.y, rect_width, rect_height}, 
                        Vector2{0.0f, rect_height}, 
                        0, WHITE
                    );

                    EndShaderMode();
                }
                EndTextureMode();
                add_bloom_effect(glow, 0.8f, shader_bloom_blur, shader_bloom_comp, shader_ext_bright);
                rlSetBlendFactors(RL_ONE_MINUS_DST_COLOR, RL_ONE, RL_FUNC_ADD);
                BeginBlendMode(BLEND_CUSTOM); {
                    Rectangle srcFlipped = { 0.0f, 0.0f, (float)glow.texture.width, -(float)glow.texture.height };
                    Rectangle dstFull = { 0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight() };
                    DrawTexturePro(glow.texture, srcFlipped, dstFull, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
                }
                EndBlendMode();
            }

            // Draw Cover
            BeginShaderMode(shader_rounded_rect);
                // apply new rectSize to frag shader
                Vector2 coverSize { float(int(cover.width*((ScreenHeight*0.47f)/cover.height))), float(int(ScreenHeight*0.47f)) };
                Vector2 coverPosi { sc_center.x, sc_center.y-(sc_center.y*0.16f) };
                float radius = int(coverSize.y*0.0225);

                int sizeLoc = GetShaderLocation(shader_rounded_rect, "rectSize");
                int radiusLoc = GetShaderLocation(shader_rounded_rect, "radius");

                Rectangle src_clip{0.0f, 0.0f, (float)cover.width, (float)cover.height};
                Rectangle cover_transfrom{coverPosi.x, coverPosi.y, coverSize.x, coverSize.y};

                bool hovering_cover = CheckCollisionPointRec(
                    GetMousePosition(), Rectangle{cover_transfrom.x-(coverSize.x/2.0f), cover_transfrom.y-(coverSize.y/2.0f), coverSize.x, coverSize.y}
                );
                static float scale = 1.04f;
                static float current_scale = 1.0f;
                if (hovering_cover) {
                    if (current_scale < scale)
                        current_scale += GetFrameTime()*60*((scale-current_scale)*0.20f);
                    if (current_scale > scale) current_scale = scale;
                    cover_transfrom.width = current_scale*coverSize.x;
                    cover_transfrom.height = current_scale*coverSize.y;
                } else {
                    if (current_scale > 1.0f)
                        current_scale = (current_scale<=1.0f)? 1.0f:(current_scale-=GetFrameTime()*60*((current_scale-1.0f)*0.20f));
                    if (current_scale < 1.0f) current_scale = 1.0f;
                    cover_transfrom.width = current_scale*coverSize.x;
                    cover_transfrom.height = current_scale*coverSize.y;
                }

                if (current_scale == 1.0f || current_scale == scale) {
                    cover_transfrom.width  = int(cover_transfrom.width);
                    cover_transfrom.height = int(cover_transfrom.height);
                }

                radius = (cover_transfrom.height*0.0225);
                SetShaderValue(shader_rounded_rect, sizeLoc, &coverSize, SHADER_UNIFORM_VEC2);
                SetShaderValue(shader_rounded_rect, radiusLoc, &radius, SHADER_UNIFORM_FLOAT);

                DrawTexturePro(
                    cover, src_clip, cover_transfrom, Vector2{cover_transfrom.width/2.0f, cover_transfrom.height/2.0f}, 0.0f, WHITE
                );
            EndShaderMode();

            DrawText(TextFormat("FPS: %d", GetFPS()), 0, 0, 20, Color{255, 255, 255, (unsigned char)(255*0.7)});

            // Draw slider bar
            float music_time_played = (music.ctxData)?GetMusicTimePlayed(music):0.0f;
            float music_length = (music.ctxData)?GetMusicTimeLength(music):0.0f;
            Vector2 slider_position = {float((ScreenWidth/2.0)-(cover.width*((ScreenHeight*0.44f)/cover.height)/2)), float(ScreenHeight*(0.76))};
            Vector2 slider_size = {float(cover.width*((ScreenHeight*0.44f)/cover.height)), float(ScreenHeight*0.0085)};
            Rectangle rect_slider_bar = { slider_position.x, slider_position.y, slider_size.x, slider_size.y };

            // Buttom UI display boundaries
            Vector2 rect_slider_box_size { ScreenWidth*0.40f, ScreenHeight*0.20f };
            Vector2 rect_slider_box_posi { sc_center.x-rect_slider_box_size.x/2.0f, sc_center.y+rect_slider_box_size.y*0.8f };
            Rectangle rect_slider_box = {rect_slider_box_posi.x, rect_slider_box_posi.y, rect_slider_box_size.x, rect_slider_box_size.y};

            bool hover_slider = CheckCollisionPointRec(GetMousePosition(), rect_slider_box);
            static float slider_scale = 1.0f; // Range: 0 ~ 1
            static float hove_slider_scale = 1.0f; static float scale_target = 1.10f;

            if (hover_slider) {
                slider_scale = (slider_scale >= 1.0f)? 1.0f:slider_scale+(60*GetFrameTime())*(0.25*(1-slider_scale));
                if (slider_scale > 1.0f) slider_scale = 1.0f;
                rect_slider_bar.width *= slider_scale;
                rect_slider_bar.x = (ScreenWidth/2.0)-(rect_slider_bar.width/2.0);

                // Slider hover aniamtion
                rect_slider_bar.width  *= hove_slider_scale;
                rect_slider_bar.height *= std::pow(hove_slider_scale, 1);
                // Update the position after scaling slider bar
                rect_slider_bar.x = slider_position.x+(slider_size.x-rect_slider_bar.width)/2;
                rect_slider_bar.y = slider_position.y+(slider_size.y-rect_slider_bar.height)/2;
                // Update slider skin scale coefficient after update the size of slider, so the collitsion check should work properly
                if (CheckCollisionPointRec(GetMousePosition(), rect_slider_bar)) {
                    if (hove_slider_scale < scale_target)
                        hove_slider_scale += GetFrameTime()*60*((scale_target-hove_slider_scale)*0.2f);
                    if (hove_slider_scale > scale_target) hove_slider_scale = scale_target;
                } else {
                    if (hove_slider_scale > 1.0f && !IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                        hove_slider_scale -= GetFrameTime()*60*((hove_slider_scale-1.0)*0.2f);
                    if (hove_slider_scale < 1.0f) hove_slider_scale = 1.0f;
                }
            } else {
                slider_scale = (slider_scale <= 0.01f)? 0.0f:slider_scale-(60*GetFrameTime())*((1.0/2*std::pow(slider_scale-1, 2)+0.025));
                rect_slider_bar.width *= slider_scale;
                rect_slider_bar.height *= slider_scale;
                rect_slider_bar.x = (ScreenWidth/2.0)-(rect_slider_bar.width/2.0);
                rect_slider_bar.y = slider_position.y+(slider_size.y-rect_slider_bar.height)/2.0f;
            }
            if (slider_scale > 0) {
                GuiSetAlpha(0.0f); // Disable the visibility of GuiSliderBar
                Rectangle rect_slider_bar1 = rect_slider_bar; // A copy used to eliminate animation transitions
                // NOTE: The scale of the real slider bar should update immediately, otherwise the slider bar will hard to drag
                if (rect_slider_bar1.width > slider_size.x) {
                    rect_slider_bar1.width = slider_size.x*scale_target;
                    rect_slider_bar1.height = slider_size.y*scale_target;
                    rect_slider_bar1.x = slider_position.x+(slider_size.x-rect_slider_bar1.width)/2;
                    rect_slider_bar1.y = slider_position.y+(slider_size.y-rect_slider_bar1.height)/2;
                }
                GuiSliderBar(
                    rect_slider_bar1, 
                    TextFormat("%02d:%02d", (int)(music_time_played/60), (int)music_time_played%60), 
                    TextFormat("%02d:%02d", (int)(music_length/60), ((int)music_length % 60)), 
                    &music_time_played, 0.0f, music_length
                );
                GuiSetAlpha(1.0f);
                // Draw new slider bar cover on it
                Rectangle x = rect_slider_bar; // Rectangle for new progress bar
                static float time_progress_ratio = 0.0f;
                if (IsMusicValid(music)) {
                    time_progress_ratio = interp_to(time_progress_ratio, music_time_played/music_length, 20);
                } else {
                    time_progress_ratio = 0.0f;
                }
                time_progress_ratio = std::clamp(time_progress_ratio, 0.0f, 1.0f);
                x.width *= time_progress_ratio;
                bool is_animation_done = (slider_scale == 1) && (hove_slider_scale == scale_target || hove_slider_scale == slider_scale);
                if (is_animation_done) {
                    rect_slider_bar.width = int(rect_slider_bar.width);
                    rect_slider_bar.height = int(rect_slider_bar.height);
                }
                DrawRectangleRounded(rect_slider_bar, 1.0f, 24, Color{ 255, 255, 255, (unsigned char)(255*0.12*std::pow(slider_scale, 1/2.0)) });
                if (x.width < x.height)
                    DrawCircle(x.x+x.width/2.0, x.y+x.height/2.0, x.width/2.0, Color{ 255, 255, 255, (unsigned char)(0.85*255*std::pow(slider_scale, 1/2.0))});
                else
                    DrawRectangleRounded(x, 1.0f, 24, Color{ 255, 255, 255, (unsigned char)(0.85*255*std::pow(slider_scale, 1/2.0)) });

                // Draw slider bar text
                float font_size = (x.height*2.25);
                Vector2 text_dimension = MeasureTextEx(font_inter, "00:00", font_size, 1);
                Vector2 textLeftPosi = Vector2{((x.x-(text_dimension.x+0.05f*rect_slider_bar.width))+0.5f), ((x.y-(text_dimension.y-x.height)/2))};
                Vector2 textRightPosi = Vector2{((x.x+rect_slider_bar.width + 0.05f*rect_slider_bar.width)+0.5f), (x.y-(text_dimension.y-x.height)/2)};
                if (is_animation_done) {
                    font_size = int(font_size);
                }
                // Text Left
                DrawTextEx(
                    font_inter,
                    TextFormat("%02d:%02d", (int)(music_time_played/60), (int)music_time_played%60),
                    textLeftPosi,
                    font_size,
                    1,
                    Color{ 255, 255, 255, (unsigned char)(255*0.5*std::pow(slider_scale, 1/2.0)) }
                );
                // Text Right
                DrawTextEx(
                    font_inter,
                    TextFormat("%02d:%02d", (int)(music_length/60), ((int)music_length % 60)),
                    textRightPosi,
                    font_size,
                    1,
                    Color{ 255, 255, 255, (unsigned char)(255*0.5*std::pow(slider_scale, 1/2.0)) }
                );
                // Draw meta data
                if (IsMusicValid(music)) {
                    float font_size = int(ScreenHeight*0.025);
                    std::string songPath = play_list.at(song_index);

                    std::string songTitle = get_meta_data(songPath.c_str()).at(0);
                    std::filesystem::path p = songPath;
                    if (songTitle.empty()) songTitle = p.stem().string();

                    std::string songArtist = get_meta_data(songPath.c_str()).at(1);

                    Vector2 text_size_title  = MeasureTextEx(font_inter, songTitle.c_str(), font_size, slider_scale*1.5f);
                    Vector2 text_size_artist = MeasureTextEx(font_inter, songArtist.c_str(), font_size, slider_scale*1.5f);

                    Vector2 title_pos{float(ScreenWidth/2.0 - text_size_title.x/2.0), float(slider_position.y-slider_size.y-text_size_title.y*2.5)};
                    if (slider_scale >= 1) {title_pos.x = int(title_pos.x); title_pos.y = int(title_pos.y);}
                    DrawTextEx(
                        font_inter, songTitle.c_str(),
                        title_pos,
                        font_size, slider_scale*1,
                        Color{ 255, 255, 255, (unsigned char)(slider_scale*0.92f*255) }
                    );
                    Vector2 artist_pos{float(ScreenWidth/2.0 - text_size_artist.x/2.0), float(slider_position.y-slider_size.y-text_size_artist.y*1.25)};
                    if (slider_scale >= 1) {artist_pos.x = int(artist_pos.x); artist_pos.y = int(artist_pos.y);}
                    DrawTextEx(
                        font_inter, songArtist.c_str(),
                        artist_pos,
                        font_size, slider_scale*1,
                        Color{ 255, 255, 255, (unsigned char)(slider_scale*0.5*255) }
                    );
                }

                // Draw control buttons
                float control_scale = std::sqrt(-2*std::pow(slider_scale, 3)+3*std::pow(slider_scale, 2));
                float control_opacity = (hover_slider)?control_scale:std::pow(control_scale, 4);
                if (control_scale <= 0.0f) control_scale = 0.0f;
                Vector2 triangle_size { static_cast<float>(ScreenHeight*0.020f*control_scale), static_cast<float>(ScreenHeight*0.020f*control_scale) };
                Vector2 triangle_posi { sc_center.x-triangle_size.x/2.0f, (slider_position.y+slider_size.y*6.0f) - triangle_size.y/2.0f }; // top left corner posi of play triangle
                float triangle_radius = triangle_size.y*0.1f;
                Color triangle_color = Color{ 255, 255, 255, static_cast<unsigned char>(255*0.90*control_opacity) };

                // Draw resume/pause button
                Vector2 playback_size { triangle_size.x+(triangle_radius+2), (triangle_size.y+triangle_radius*3+2) };
                Vector2 playback_posi { triangle_posi.x-(triangle_radius/2.0f+2), triangle_posi.y-(triangle_radius/2.0f+2) };
                Rectangle actual_playback_button { playback_posi.x, playback_posi.y, playback_size.x, playback_size.y };

                // Playback button hover animation
                static float playback_scale = 1.0f;
                float playback_scale_target = 1.4f;
                bool hover_playback = CheckCollisionPointRec(GetMousePosition(), actual_playback_button);

                if ((IsMouseButtonDown(MOUSE_BUTTON_LEFT) && hover_playback) || IsKeyDown(KEY_SPACE)) {
                    playback_scale = interp_to(playback_scale, (IsKeyDown(KEY_SPACE))?0.6f:0.8f, (IsKeyDown(KEY_SPACE))?18.0f:12.0f); // Click animation
                } else {
                    playback_scale = interp_to_2(playback_scale, hover_playback, playback_scale_target, 1.0f, 12.0f);
                }

                actual_playback_button.width  *= playback_scale;
                actual_playback_button.height *= playback_scale;
                actual_playback_button.x -= (actual_playback_button.width-playback_size.x)/2.0f;
                actual_playback_button.y -= (actual_playback_button.height-playback_size.y)/2.0f;

                // Draw actual playback button ▶/❚❚
                GuiSetAlpha(0);
                if (GuiButton(actual_playback_button,""))
                    pause_or_resume_music(music, is_paused);
                GuiSetAlpha(1);
                // Draw play button skin ▶
                if (!IsMusicStreamPlaying(music)) {
                    Vector2 play_button_posi = triangle_posi;
                    Vector2 play_button_size = triangle_size;
                    float play_button_radius = triangle_radius;

                    // Handle hover animation
                    play_button_size.x *= playback_scale;
                    play_button_size.y *= playback_scale;
                    play_button_posi.x -= (play_button_size.x-triangle_size.x)/4.0f;
                    play_button_posi.y -= (play_button_size.y-triangle_size.y)/2.0f;

                    play_button_radius = play_button_size.y*0.1f;

                    draw_triangle_rounded(
                        shader_rounded_triangle,
                        play_button_posi,
                        play_button_size,
                        play_button_radius,
                        triangle_color
                    );
                }
                // Draw pause button ❚❚
                else {
                    Vector2 pause_size = { triangle_size.x*0.40f, (triangle_radius*2.0f) + triangle_size.y };
                    Vector2 pause_posi = {triangle_posi.x-triangle_radius, triangle_posi.y-1-pause_size.y*0.05f};
                    Vector4 tint_color = ColorNormalize(triangle_color);
                    Rectangle pause1 = { pause_posi.x, pause_posi.y, pause_size.x, pause_size.y };
                    Rectangle pause2 = { (pause1.x+pause1.width)+pause1.width*0.5f, pause1.y, pause1.width, pause1.height };
                    Color pause_color = triangle_color;

                    // Handle animation
                    pause1.width *= playback_scale;
                    pause1.height *= playback_scale;
                    pause1.x -= (pause1.width-pause_size.x);
                    pause1.y -= (pause1.height-pause_size.y)/2.0f;

                    pause2.width *= playback_scale;
                    pause2.height *= playback_scale;
                    pause2.x += (pause2.width-pause_size.x)/4.0f;
                    pause2.y -= (pause2.height-pause_size.y)/2.0f;

                    pause_size = Vector2{ pause1.width, pause1.height };

                    // Draw pause button by shader mode
                    BeginShaderMode(shader_rounded_rectangle);
                        static Image img_white = GenImageColor(1, 1, WHITE);
                        static Texture2D texture_white = LoadTextureFromImage(img_white);

                        int size_loc = GetShaderLocation(shader_rounded_rectangle, "rectSize");
                        int radius_loc = GetShaderLocation(shader_rounded_rectangle, "radius");
                        int tint_loc = GetShaderLocation(shader_rounded_rectangle, "tintColor");

                        float rectangle_radius = pause_size.x*0.35;
                        SetShaderValue(shader_rounded_rectangle, size_loc, &pause_size, SHADER_UNIFORM_VEC2);
                        SetShaderValue(shader_rounded_rectangle, radius_loc, &rectangle_radius, SHADER_UNIFORM_FLOAT);
                        SetShaderValue(shader_rounded_rectangle, tint_loc, &tint_color, SHADER_UNIFORM_VEC4);

                        DrawTexturePro(texture_white, Rectangle{0, 0, 1, 1}, pause1, Vector2{0, 0}, 0.0f, pause_color);
                        DrawTexturePro(texture_white, Rectangle{0, 0, 1, 1}, pause2, Vector2{0, 0}, 0.0f, pause_color);
                    EndShaderMode();
                }

                // Draw previous song button ⏮
                Vector2 triangle_prev_size = { 0.7f*triangle_size.x, 0.7f*triangle_size.y };
                Vector2 triangle_prev_posi = { triangle_posi.x-triangle_size.x*3, triangle_posi.y - (triangle_radius/2.0f-1) + triangle_prev_size.y/4.0f };
                Vector2 triangle_prev_posi2 = { triangle_prev_posi.x+triangle_prev_size.x+triangle_radius, triangle_prev_posi.y };

                // Draw real prev button
                Vector2 prev_button_size { triangle_prev_size.x+triangle_size.x, triangle_prev_size.y+triangle_radius*3 };
                Vector2 prev_button_posi { triangle_prev_posi.x-triangle_size.x/2.0f-triangle_radius*2.0f, triangle_prev_posi.y-triangle_radius };
                Rectangle prev_button_bounds { prev_button_posi.x, prev_button_posi.y, prev_button_size.x, prev_button_size.y };

                static float prev_button_scale = 1.0f;
                float prev_button_scale_target = 1.4f;
                bool is_hover_prev_button = CheckCollisionPointRec(GetMousePosition(), prev_button_bounds);

                // Handle hover and click animation
                if ((IsMouseButtonDown(MOUSE_BUTTON_LEFT) && is_hover_prev_button) || (IsKeyDown(KEY_LEFT) && (IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)))) {
                    prev_button_scale = interp_to(prev_button_scale, 0.8f, 12.0f);
                } else {
                    if (is_hover_prev_button)
                        prev_button_scale += 12.0f*(1.0/90)*(prev_button_scale_target-prev_button_scale);
                    else
                        prev_button_scale += 12.0f*(1.0/90)*(1-prev_button_scale);
                    prev_button_scale = std::clamp(prev_button_scale, 1.0f, prev_button_scale_target);
                }

                prev_button_bounds.width  *= prev_button_scale;
                prev_button_bounds.height *= prev_button_scale;
                prev_button_bounds.x -= (prev_button_bounds.width-prev_button_size.x)/2.0f;
                prev_button_bounds.y -= (prev_button_bounds.height-prev_button_size.y)/2.0f;

                GuiSetAlpha(0);
                    is_prev_song_button_press = GuiButton(prev_button_bounds, "");
                GuiSetAlpha(1);

                // Draw previous song button skin ⏮
                Vector2 left_prev_size1 = triangle_prev_size;
                Vector2 left_prev_posi1 = triangle_prev_posi;
                left_prev_size1.x *= prev_button_scale;
                left_prev_size1.y *= prev_button_scale;
                left_prev_posi1.x -= (left_prev_size1.x-triangle_prev_size.x)/2.0f;
                left_prev_posi1.y -= (left_prev_size1.y-triangle_prev_size.y)/2.0f;

                Vector2 left_prev_size2 = triangle_prev_size;
                Vector2 left_prev_posi2 = triangle_prev_posi2;
                left_prev_size2.x *= prev_button_scale;
                left_prev_size2.y *= prev_button_scale;
                left_prev_posi2.x += (left_prev_size2.x-triangle_prev_size.x)/2.0f;
                left_prev_posi2.y -= (left_prev_size2.y-triangle_prev_size.y)/2.0f;

                draw_triangle_rounded(
                    shader_rounded_triangle,
                    left_prev_posi1,
                    left_prev_size1,
                    triangle_radius,
                    triangle_color,
                    true
                );
                draw_triangle_rounded(
                    shader_rounded_triangle,
                    left_prev_posi2,
                    left_prev_size2,
                    triangle_radius,
                    triangle_color,
                    true
                );

                // Draw next song button ⏭
                triangle_prev_posi = { triangle_posi.x+triangle_size.x*3, triangle_posi.y - (triangle_radius/2.0f-1) + triangle_prev_size.y/4.0f };
                triangle_prev_posi2 = { triangle_prev_posi.x+triangle_prev_size.x+triangle_radius, triangle_prev_posi.y };
                Rectangle next_button_bounds = prev_button_bounds; next_button_bounds.x = triangle_prev_posi.x-triangle_radius;
                Vector2 next_button_size { next_button_bounds.width, next_button_bounds.height };

                static float next_button_scale = 1.0f;
                float next_button_scale_target = 1.4f;
                bool is_hover_next_button = CheckCollisionPointRec(GetMousePosition(), next_button_bounds);

                // Handle hover and click animation
                if ((IsMouseButtonDown(MOUSE_BUTTON_LEFT) && is_hover_next_button) || (IsKeyDown(KEY_RIGHT) && (IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)))) {
                    next_button_scale = interp_to(next_button_scale, 0.8f, 12.0f);
                } else {
                    if (is_hover_next_button)
                        next_button_scale += 12.0f*(1.0/90)*(next_button_scale_target-next_button_scale);
                    else
                        next_button_scale += 12.0f*(1.0/90)*(1-next_button_scale);
                    next_button_scale = std::clamp(next_button_scale, 1.0f, next_button_scale_target);
                }

                next_button_bounds.width  *= next_button_scale;
                next_button_bounds.height *= next_button_scale;
                next_button_bounds.x -= (next_button_bounds.width-next_button_size.x)/2.0f;
                next_button_bounds.y -= (next_button_bounds.height-next_button_size.y)/2.0f;

                Vector2 right_next_size1 = triangle_prev_size;
                Vector2 right_next_posi1 = triangle_prev_posi;
                right_next_size1.x *= next_button_scale;
                right_next_size1.y *= next_button_scale;
                right_next_posi1.x -= (right_next_size1.x-triangle_prev_size.x)/2.0f;
                right_next_posi1.y -= (right_next_size1.y-triangle_prev_size.y)/2.0f;

                Vector2 right_next_size2 = triangle_prev_size;
                Vector2 right_next_posi2 = triangle_prev_posi2;
                right_next_size2.x *= next_button_scale;
                right_next_size2.y *= next_button_scale;
                right_next_posi2.x += (right_next_size2.x-triangle_prev_size.x)/2.0f;
                right_next_posi2.y  = right_next_posi1.y;

                // Draw ⏭
                GuiSetAlpha(0);
                    is_next_song_button_press = GuiButton(next_button_bounds, "");
                GuiSetAlpha(1);
                draw_triangle_rounded(
                    shader_rounded_triangle,
                    right_next_posi1,
                    right_next_size1,
                    triangle_radius,
                    triangle_color
                );
                draw_triangle_rounded(
                    shader_rounded_triangle,
                    right_next_posi2,
                    right_next_size2,
                    triangle_radius,
                    triangle_color
                );

            }

            // Draw volume control (posision and size are reletived to progress slider bar)
            static float music_volume = 1.0f;
            static float slider_volume = 1.0f;
            Vector2 volume_slider_bounds_size { cover.width*((ScreenHeight*0.44f)/cover.height)*0.2f, ScreenHeight*0.0085f };
            Vector2 volume_slider_bounds_posi {slider_position.x + volume_slider_bounds_size.x*0.2f, slider_position.y + volume_slider_bounds_size.y*5.5f};
            volume_slider_bounds_size.x *= slider_scale;
            volume_slider_bounds_posi.x += (cover.width*((ScreenHeight*0.44f)/cover.height)*0.2f*2 - slider_scale*cover.width*((ScreenHeight*0.44f)/cover.height)*0.2f*2);
            Rectangle volume_slider_bounds { volume_slider_bounds_posi.x, volume_slider_bounds_posi.y, volume_slider_bounds_size.x, volume_slider_bounds_size.y};
            Rectangle volume_slider_hover_bounds {volume_slider_bounds_posi.x-(volume_slider_bounds_size.x*1.5f-volume_slider_bounds_size.x)/2.0f, volume_slider_bounds_posi.y-volume_slider_bounds_size.y*2.0f + volume_slider_bounds_size.y/2.0f, volume_slider_bounds_size.x*1.5f, volume_slider_bounds_size.y*4.0f};
            bool is_hover_volume_slider = CheckCollisionPointRec(GetMousePosition(), volume_slider_hover_bounds);

            static float volume_slider_scale = 1.0f;
            float volume_slider_scale_target = 1.4f;
            if (is_hover_volume_slider) {
                volume_slider_scale = interp_to(volume_slider_scale, 1.0f, 14);
            } else {
                volume_slider_scale = inter_to_ease_in(volume_slider_scale, 1.0f, 0.0f, 1);
            }
            volume_slider_scale = std::clamp(volume_slider_scale, 0.0f, 1.0f);
            volume_slider_bounds.width *= volume_slider_scale;
            volume_slider_hover_bounds.width *= volume_slider_scale;

            if (slider_scale > 0) {
                DrawRectangleRoundedLines(volume_slider_hover_bounds, 1.0f, 32, Color{255, 255, 255, static_cast<unsigned char>(0.1*255*std::pow(volume_slider_scale, 1/2.0))});
                GuiSetAlpha(0.0f);
                GuiSliderBar(volume_slider_bounds, "", "", &music_volume, 0.0f, 1.0f);
                GuiSetAlpha(1.0f);
                slider_volume = std::clamp(interp_to(slider_volume, music_volume, 14.0f), 0.0f, 1.0f);
                gui_draw_rounded_slider_bar(volume_slider_bounds, "", "", &slider_volume, 0.0f, 1.0f, Color{255, 255, 255, static_cast<unsigned char>(0.85*255*std::pow(volume_slider_scale, 1/2.0))}, false);
            }
            if (IsMusicValid(music)) SetMusicVolume(music, music_volume);

            if (music.ctxData != nullptr && abs(music_time_played-GetMusicTimePlayed(music))>0.5f) SeekMusicStream(music, music_time_played);

        EndDrawing();
    }

    std::cout << "\033[?25h" << std::endl;
    UnloadImage(img_cover);
    UnloadTexture(cover);
    UnloadTexture(cover_bg);
    UnloadTexture(cover_frame);
    UnloadShader(shader_rounded_rect);
    rb_free(&ring_buffer);

    CloseWindow();

    return 0;
}

void callback(void *bufferData, unsigned int frames)
{
    unsigned int channels = 2;
    float *samples = (float *)bufferData;
    unsigned int total_samples = frames * channels;

    // Copy current audio data to global ring buffer.
    if (!rb_is_full(&ring_buffer) && mtx.try_lock()) {
        for (unsigned int i = 0; i < total_samples; i+=channels) {
            float current_sample = 0.0f;

            for (unsigned int j = 0; j < channels; ++j) {
                current_sample += samples[i+j];
            }
            current_sample /= channels;

            if (!rb_is_full(&ring_buffer)) {
                rb_push(&ring_buffer, current_sample);
                ring_buffer.sample_count += 1;
            }
            else
                break;
        }
        mtx.unlock();
    }
}

// FFT Code from https://cp-algorithms.com/algebra/fft.html
void fft(std::vector<std::complex<float>> & out)
{
    using cf = std::complex<float>;
    int n = out.size();

    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;

        if (i < j)
            std::swap(out[i], out[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        double ang = 2 * PI / len;
        cf wlen(cos(ang), sin(ang));
        for (int i = 0; i < n; i += len) {
            cf w(1);
            for (int j = 0; j < len / 2; j++) {
                cf u = out[i+j], v = out[i+j+len/2] * w;
                out[i+j] = u + v;
                out[i+j+len/2] = u - v;
                w *= wlen;
            }
        }
    }
}

float map_range(float in, float from_min, float from_max, float to_min, float to_max)
{
    if (in > from_max)
        return to_max;
    else if (in < from_min)
        return to_min;
    else
        return (to_max-to_min)/(from_max-from_min)*(in-from_min)+to_min;
}

// Extract the sum of amplitudes from a specific frequency range and audio data block.
float get_freq_amp(float freq_low, float freq_hight, AudioStream stream, const std::vector<std::complex<float>> &fft_output)
{
    int N1 = (freq_low*FFT_SIZE)/stream.sampleRate;
    int N2 = (freq_hight*FFT_SIZE)/stream.sampleRate;

    N1 = std::max(0, N1);
    N2 = std::min(N2, (FFT_SIZE / 2)+1);

    // AMP
    float amp = 0.0f;

    for (int i = N1; i <= N2; ++i) {
        if (i < fft_output.size()) {
            if (i < FFT_SIZE/2) 
                amp += std::abs(fft_output[i]) / (FFT_SIZE/2);
        }
        else
            break; 
    }

    float db = 20.0f * log10f(amp + 1e-6f);
    return amp;
    // return map_range(std::clamp(60+db, 0.0f, 60.0f), 0, 60, 0, 600);
}

// Copy audio data from global ring buffer and applying FFT on it.
void update_fft_buffer(std::vector<std::complex<float>> & fft_output)
{
    if (ring_buffer.sample_count >= HOP_SIZE && mtx.try_lock()) {
        for (int i = 0; i < FFT_SIZE; ++i) {
            if (i == HOP_SIZE) ring_buffer.sample_count = 0;

            if (i < HOP_SIZE)
                fft_output[i] = std::complex<float>(rb_pop(&ring_buffer), 0.0f);
            else
                fft_output[i] = std::complex<float>(ring_buffer.items[(ring_buffer.head+i)%ring_buffer.capacity], 0.0f);
        }
        mtx.unlock();

        // Applying Hann Window before FFT
        for (int i = 0; i < FFT_SIZE; ++i) {
            float window =
                0.5f * (1.0f -
                cos(2.0f * PI * i / (FFT_SIZE - 1)));

            fft_output[i] *= window;
        }

        fft(fft_output);
    }
}

// Move window by press LMB (Code from LLM)
void event_drag_window()
{
    Vector2 windowPosition = GetWindowPosition();
    static Vector2 dragOffset = { 0, 0 };
    static bool isDragging = false;

    if (IsKeyDown(KEY_LEFT_ALT) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        isDragging = true;
        dragOffset = GetMousePosition();
    }

    if (isDragging) {
        Vector2 mouseOnScreen = GetWindowPosition(); 
        Vector2 currentMouse = GetMousePosition();

        windowPosition.x += (currentMouse.x - dragOffset.x);
        windowPosition.y += (currentMouse.y - dragOffset.y);
        
        SetWindowPosition((int)windowPosition.x, (int)windowPosition.y);
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        isDragging = false;
    }
}

// ### Load cover from audio file and update cover size to fit the window
// filePath: audio file path
// shader: 
// img_cover: store original audio cover which load from audio metadata
// cover: load from resized img_cover
// cover_bg: cover with gaussian blur as window background
void load_and_update_cover(const char *filePath, Shader &shader, Image &img_cover, Texture &cover, Texture &cover_bg, int ScreenHeigh)
{
    Image img = (filePath)?load_cover(filePath):ImageCopy(img_cover);
    UnloadImage(img_cover);
    img_cover = ImageCopy(img);

    // reload cover texture from resized image
    ImageResize(&img, img.width*((ScreenHeigh*0.5)/img.height), ScreenHeigh*0.5);
    UnloadTexture(cover);
    cover = LoadTextureFromImage(img);

    // apply new rectSize to frag shader
    Vector2 rectSize { (float)cover.width, (float)cover.height };
    float radius = 15.0f;

    int sizeLoc = GetShaderLocation(shader, "rectSize");
    int radiusLoc = GetShaderLocation(shader, "radius");

    SetShaderValue(shader, sizeLoc, &rectSize, SHADER_UNIFORM_VEC2);
    SetShaderValue(shader, radiusLoc, &radius, SHADER_UNIFORM_FLOAT);

    // reload cover_bg texture from resized image
    float scr_aspect_ratio = (float)GetScreenWidth()/GetScreenHeight();
    float img_aspect_ratio = (float)img.width/img.height;
    ImageBlurGaussian(&img, 20);
    ImageResize(
        &img,
        ((scr_aspect_ratio)>(img_aspect_ratio))?(GetScreenWidth()):(img.width*((float)GetScreenHeight()/img.height)), 
        ((scr_aspect_ratio)>(img_aspect_ratio))?(img.height*((float)GetScreenWidth()/img.width)):(GetScreenHeight())
    );
    UnloadTexture(cover_bg);
    cover_bg = LoadTextureFromImage(img);

    UnloadImage(img);
}

void update_cover_frame(Texture &cover_frame, const Texture &cover)
{
    float thick = 1.007f;
    float opacity = 0.2f;
    Image img = GenImageColor(thick*cover.width, thick*cover.height, Color{ 255, 255, 255, (unsigned char)(opacity*255) });

    UnloadTexture(cover_frame);
    cover_frame = LoadTextureFromImage(img);

    UnloadImage(img);
}

void load_cover_from_file(Texture &cover, Texture &cover_bg, const char *filePath)
{
    Image img = load_cover(filePath);

    UnloadTexture(cover);
    cover = LoadTextureFromImage(img);
    SetTextureFilter(cover, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(cover, TEXTURE_WRAP_CLAMP);

    ImageResize(&img, img.width*(512.0f/img.height), 512);
    ImageBlurGaussian(&img, 20);
    UnloadTexture(cover_bg);
    cover_bg = LoadTextureFromImage(img);

    UnloadImage(img);
}

// Reload Music and Cover, return true if loaded successfully
bool reload_music(Music& music, Texture2D& cover, Texture2D& cover_bg, const char *filePath)
{
    Music droppedFile = LoadMusicStream(filePath);

    if (droppedFile.ctxData != nullptr) {
        if (music.ctxData != nullptr) {
            DetachAudioStreamProcessor(music.stream, callback);
            UnloadMusicStream(music);
        }

        load_cover_from_file(cover, cover_bg, filePath);

        music = droppedFile; music.looping = false;
        PlayMusicStream(music);
        AttachAudioStreamProcessor(music.stream, callback);

        SetWindowTitle(filePath);

        return true;
    }

    return false;
}

// Draw rounded corner triangle.
void draw_triangle_rounded(Shader rounded_triangle, Vector2 triangle_posi, Vector2 triangle_size, float radius, Color color, bool flip)
{
    int ScreenWidth  = GetScreenWidth();
    int ScreenHeight = GetScreenHeight();

    BeginShaderMode(rounded_triangle);
        Vector2 bound_size = triangle_size;
        Vector2 bound_posi = triangle_posi;

        // Debug
        if (0) {
            bound_posi.x = GetMousePosition().x;
            bound_posi.y = GetMousePosition().y;
            static float scale = 1.0f;
            scale += 0.5*GetMouseWheelMove();
            bound_size.x *= scale;
            bound_size.y *= scale;
        }

        Vector2 u_resolution = { float(ScreenWidth), float(ScreenHeight) };
        Vector2 u_p0 = { bound_posi.x, bound_posi.y };  // top left
        Vector2 u_p1 = { u_p0.x, u_p0.y+bound_size.y }; // bottom of top left
        Vector2 u_p2 = { u_p0.x+(u_p1.y-u_p0.y)*std::sqrt(3.0f)/2.0f, u_p0.y+(u_p1.y-u_p0.y)/2.0f }; // middle right
        if (flip) {
            // u_p0.x += bound_size.x;
            // u_p1 = Vector2{ u_p0.x, u_p0.y+bound_size.y };
            u_p2 = { u_p0.x-(u_p1.y-u_p0.y)*std::sqrt(3.0f)/2.0f, u_p0.y+(u_p1.y-u_p0.y)/2.0f };
            bound_posi.x -= bound_size.x;
        }
        // float u_radius = bound_size.y*0.1;
        float u_radius = radius;

        SetShaderValue(rounded_triangle, GetShaderLocation(rounded_triangle, "u_resolution"), &u_resolution, SHADER_UNIFORM_VEC2);
        SetShaderValue(rounded_triangle, GetShaderLocation(rounded_triangle, "u_p0"), &u_p0, SHADER_UNIFORM_VEC2);
        SetShaderValue(rounded_triangle, GetShaderLocation(rounded_triangle, "u_p1"), &u_p1, SHADER_UNIFORM_VEC2);
        SetShaderValue(rounded_triangle, GetShaderLocation(rounded_triangle, "u_p2"), &u_p2, SHADER_UNIFORM_VEC2);
        SetShaderValue(rounded_triangle, GetShaderLocation(rounded_triangle, "u_radius"), &u_radius, SHADER_UNIFORM_FLOAT);

        // DrawRectangle(0, 0, ScreenWidth, ScreenHeight, WHITE);
        Vector2 canvas_size = { bound_size.x+u_radius*4, bound_size.y+u_radius*4 };
        Vector2 canvas_posi = { bound_posi.x+bound_size.x/2-canvas_size.x/2, bound_posi.y-canvas_size.y/8 };
        DrawRectangle(canvas_posi.x, canvas_posi.y, canvas_size.x, canvas_size.y, color);
    EndShaderMode();
}

void pause_or_resume_music(Music &music, bool &is_paused)
{
    if (IsMusicStreamPlaying(music)) {
        PauseMusicStream(music);
        is_paused = true;
    } else {
        ResumeMusicStream(music);
        is_paused = false;
    }
}

// Ease out
float interp_to(float current, const float &target, const float &speed)
{
    float delta = target - current;
    current += speed*GetFrameTime()*delta;

    if ((delta > 0 && current > target) || (delta < 0 && current < target))
        return target;

    return current;
}

// Interpolate to target1 or target1, switching based on specified conditions.
// If condition is true: interp to target1
// Return value will not exceed the target value.
float interp_to_2(float current, const bool &is_target1, float target1, float target2, const float &speed)
{
    if (is_target1) {
        current = interp_to(current, target1, speed);
    } else {
        current = interp_to(current, target2, speed);
    }

    return current;
}

// NOTE: this function need a rework
float inter_to_ease_in(float current, const float &start, float target, const float &speed)
{
    current -= (60*GetFrameTime())*((1.0/2*std::pow(current-1, 2)+0.025));

    return current;
}

// Draw a custom visual for slider bar but the logic handdled by raygui
int gui_draw_rounded_slider_bar(Rectangle bounds, const char *textLeft, const char *textRight, float *value, float minValue, float maxValue, Color color, bool is_handdle_logic)
{
    int val = 0;

    if (is_handdle_logic) {
        GuiSetAlpha(0);
        val = GuiSliderBar(bounds, textLeft, textRight, value, minValue, maxValue);
        GuiSetAlpha(1);
    }

    Rectangle x = bounds;
    x.width *= *value / maxValue;

    Color slider_bg_color = color;
    slider_bg_color.a *= 0.1f;
    DrawRectangleRounded(bounds, 1.0f, 24, slider_bg_color);
    if (x.width < x.height)
        DrawCircle(x.x+x.width/2.0, x.y+x.height/2.0, x.width/2.0, color);
    else
        DrawRectangleRounded(x, 1.0f, 24, color);

    return val;
}

void add_bloom_effect(RenderTexture2D &output, float bloomStrength, Shader blur, Shader comp, Shader ext_bright)
{
    float quality = 0.6f;
    int radius = 2;

    static RenderTexture2D blur_horiz = LoadRenderTexture(output.texture.width * quality, output.texture.height * quality);
    static RenderTexture2D blur_vert = LoadRenderTexture(output.texture.width * quality, output.texture.height * quality);
    static RenderTexture2D final_result = LoadRenderTexture(output.texture.width, output.texture.height);
    SetTextureWrap(blur_horiz.texture, TEXTURE_WRAP_CLAMP);
    SetTextureWrap(blur_vert.texture, TEXTURE_WRAP_CLAMP);
    SetTextureWrap(final_result.texture, TEXTURE_WRAP_CLAMP);

    SetTextureFilter(blur_horiz.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(blur_vert.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(final_result.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(output.texture, TEXTURE_FILTER_BILINEAR);

    if ((blur_horiz.texture.width != int(output.texture.width * quality)) || (blur_horiz.texture.height != int(output.texture.height * quality))) {
        UnloadRenderTexture(blur_horiz);
        UnloadRenderTexture(blur_vert);
        UnloadRenderTexture(final_result);

        blur_horiz = LoadRenderTexture(output.texture.width * quality, output.texture.height * quality);
        blur_vert = LoadRenderTexture(output.texture.width * quality, output.texture.height * quality);
        final_result = LoadRenderTexture(output.texture.width, output.texture.height);

        SetTextureWrap(blur_horiz.texture, TEXTURE_WRAP_CLAMP);
        SetTextureWrap(blur_vert.texture, TEXTURE_WRAP_CLAMP);
        SetTextureWrap(final_result.texture, TEXTURE_WRAP_CLAMP);

        SetTextureFilter(blur_horiz.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureFilter(blur_vert.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureFilter(final_result.texture, TEXTURE_FILTER_BILINEAR);
    }

    // int locThreshold = GetShaderLocation(shThreshold, "threshold");
    int locTexelSize = GetShaderLocation(blur, "texelSize");
    int locDirection = GetShaderLocation(blur, "direction");
    int locBloomTex = GetShaderLocation(comp, "bloomTexture");
    int locStrength = GetShaderLocation(comp, "bloomStrength");

    // float threshold = 0.75f;
    // float bloomStrength = 0.85f;
    Vector2 blurTexelSize = { 1.0f / blur_vert.texture.width, 1.0f / blur_vert.texture.height };
    Vector2 horiz = { 1.0f, 0.0f };
    Vector2 vert = { 0.0f, 1.0f };

    Rectangle srcFlipped = { 0.0f, 0.0f, (float)output.texture.width, -(float)output.texture.height };
    Rectangle dstFull = { 0.0f, 0.0f, (float)output.texture.width, (float)output.texture.height };
    Rectangle blurSrcFlipped = { 0.0f, 0.0f, (float)blur_vert.texture.width, -(float)blur_vert.texture.height };
    Rectangle blurDstFull = { 0.0f, 0.0f, (float)blur_vert.texture.width, (float)blur_vert.texture.height };

    // SetShaderValue(shThreshold, locThreshold, &threshold, SHADER_UNIFORM_FLOAT);
    SetShaderValue(blur, locTexelSize, &blurTexelSize, SHADER_UNIFORM_VEC2);
    SetShaderValue(comp, locStrength, &bloomStrength, SHADER_UNIFORM_FLOAT);

    BeginTextureMode(blur_vert);
        ClearBackground(BLANK);
        BeginShaderMode(ext_bright);
            DrawTexturePro(output.texture, srcFlipped, blurDstFull, Vector2{ 0, 0 }, 0.0f, WHITE);
        EndShaderMode();
    EndTextureMode();

    for (int i = 0; i < radius; i++) {
        BeginTextureMode(blur_horiz);
            ClearBackground(BLANK);
            BeginShaderMode(blur);
                SetShaderValue(blur, locDirection, &horiz, SHADER_UNIFORM_VEC2);
                DrawTextureRec(blur_vert.texture, blurSrcFlipped, Vector2{ 0.0f, 0.0f }, WHITE);
            EndShaderMode();
        EndTextureMode();

        BeginTextureMode(blur_vert);
            ClearBackground(BLANK);
            BeginShaderMode(blur);
                SetShaderValue(blur, locDirection, &vert, SHADER_UNIFORM_VEC2);
                DrawTextureRec(blur_horiz.texture, blurSrcFlipped, Vector2{ 0.0f, 0.0f }, WHITE);
            EndShaderMode();
        EndTextureMode();
    }

    BeginTextureMode(final_result);
        ClearBackground(BLANK);
        DrawTexturePro(output.texture, srcFlipped, dstFull, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
    EndTextureMode();

    BeginTextureMode(output);
        ClearBackground(BLANK);
        BeginShaderMode(comp);
            SetShaderValueTexture(comp, locBloomTex, blur_vert.texture);
            DrawTexturePro(final_result.texture, srcFlipped, dstFull, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
            // DrawTexturePro(blur_horiz.texture, blurSrcFlipped, dstFull, Vector2{ 0.0f, 0.0f }, 0.0f, Color{ 255, 255, 255, (unsigned char)(1.0*255) });
        EndShaderMode();
    EndTextureMode();

}

#ifdef DEBUG

void free_resource(void *data)
{
    UnloadFileData((unsigned char *)data);
}

void *load_resource(const char *file_path, size_t *size)
{
    int dataSize = 0;
    void *data = LoadFileData(file_path, &dataSize);
    *size = dataSize;

    #if defined(_WIN32)
    if (data != NULL) {
        char *new_data = (char *)RL_MALLOC(dataSize + 1);
        memcpy(new_data, data, dataSize);
        new_data[dataSize] = '\0';

        UnloadFileData((unsigned char *)data);
        data = new_data;
    }
    #endif

    return data;
}

#else

#include "bundle.h"

void free_resource(void *data)
{
    (void)data;
}

void *load_resource(const char *file_path, size_t *size)
{
    for (size_t i = 0; i < (sizeof(resources)/sizeof(Resource)); ++i) {
        if (std::strcmp(file_path, resources[i].file_path) == 0) {
            *size = resources[i].size;
            return (void*)(&bundle[resources[i].offset]);
        }
    }

    return nullptr;
}

#endif
