#version 330

in vec2 fragTexCoord; // Start from top-left corner
in vec4 fragColor;
in vec4 colDiffuse;

uniform sampler2D texture0;

uniform vec2 u_resolution;

out vec4 finalColor;

vec4 adjustSaturation(vec4 color, float adjustment)
{
    float intensity = dot(color.rgb, vec3(0.2126, 0.7152, 0.0722));

    vec3 mixedRGB = mix(vec3(intensity), color.rgb, max(0.0, adjustment));

    return vec4(mixedRGB, color.a);
}

// Code modified from raylib/examples/shaders/.../bloom.fs
vec4 bloom()
{
    vec2 size = u_resolution;   // Framebuffer size
    float samples = 5.0;        // Pixels per axis; higher = bigger glow, worse performance
    float quality = 1*0.45;     // Defines size factor: Lower = smaller glow, better quality
    quality = 2.0;

    vec4 sum = vec4(0);
    vec2 sizeFactor = vec2(1)/size*quality;

    // Texel color fetching from texture sampler
    vec4 source = texture2D(texture0, fragTexCoord);
    vec4 colDiffuse = source+(0.9 - ((source.x+source.y+source.z)/3.0));

    int range = int(samples-1)/2;            // should be = (samples - 1)/2;

    for (int x = -range; x <= range; x++) {
        for (int y = -range; y <= range; y++) {
            sum += texture2D(texture0, fragTexCoord + vec2(x, y)*sizeFactor);
        }
    }

    // Calculate final fragment color
    vec4 o = ((sum/(samples*samples)) + source)*colDiffuse;

    return o;
}

void main()
{
    vec2 sc_uv = fragTexCoord.xy / u_resolution.xy;
    vec4 texColor = texture(texture0, fragTexCoord);

    vec4 o = bloom();
    o.rgb += (0.5 - ((o.x+o.y+o.z)/3.0));
    o = adjustSaturation(o, 3);

    // finalColor = o;
    // finalColor = texture(texture0, fragTexCoord);
    finalColor = mix(o, texColor, float(texColor.a));
}