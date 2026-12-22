#ifndef TAGLIB_STATIC
#define TAGLIB_STATIC
#endif

#include "raylib.h"
#include "taglib/fileref.h"
#include "taglib/flac/flacfile.h"
#include "taglib/tag.h"

#include <vector>
#include <string>

Image load_cover(const char * filePath)
{
    TagLib::FileRef f(filePath);

    if (!f.isNull()) {
        TagLib::List<TagLib::VariantMap> complexPics = f.file()->complexProperties("PICTURE");
        if (!complexPics.isEmpty()) {
            TagLib::VariantMap picMap = complexPics.front();

            TagLib::ByteVector imgData = picMap["data"].toByteVector();
            TagLib::String mimeType = picMap["mimeType"].toString();

            if (!imgData.isEmpty()) {
                const char* fileTypeHint = ".jpg";
                if (mimeType == "image/png") {
                    fileTypeHint = ".png";
                }

                Image img = LoadImageFromMemory(
                    fileTypeHint, 
                    reinterpret_cast<const unsigned char*>(imgData.data()), 
                    imgData.size()
                );

                return img;
            }
        }
    }

    TraceLog(LOG_INFO, "TAGLIB: Can't load audio cover from metadata");
    return GenImageColor(1, 1, CLITERAL(Color){ 32, 32, 32, 0 });
}

// Returns an vector containing metadata: `[title, artist, album]`
std::vector<std::string> get_meta_data(const char *filePath)
{
    TagLib::FileRef f(filePath);
    std::vector<std::string> meta_data(3, "");

    if (!f.isNull() && f.tag()) {
        auto tag = f.tag();
        meta_data.at(0) = tag->title().to8Bit();
        meta_data.at(1) = tag->artist().to8Bit();
        meta_data.at(2) = tag->album().to8Bit();
    }

    return meta_data;
}