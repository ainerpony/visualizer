#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec2 rectSize;   // Image width and height
uniform float radius;    // Corner radius

uniform vec2 u_resolution;

out vec4 finalColor;

float sdRoundedBox(vec2 p, vec2 b, float r)
{
    if (p.y > 0.0) return 0.0;
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0f)) + min(max(q.x, q.y), 0.0f) - r;
}

vec4 adjustSaturation(vec4 color, float adjustment)
{
    float intensity = dot(color.rgb, vec3(0.2126, 0.7152, 0.0722));

    vec3 mixedRGB = mix(vec3(intensity), color.rgb, max(0.0, adjustment));

    return vec4(mixedRGB, color.a);
}

// Set the average brightness of the color to a specified level value.
vec4 setBrightness(vec4 color, float level)
{
    color += (level - ((color.x+color.y+color.z)/3.0));
    return color;
}

vec4 style_01()
{
    vec2 p = (fragTexCoord - 0.5f) * rectSize;
    float dist = sdRoundedBox(p, rectSize * 0.5f, radius);

    vec4 texColor = texture(texture0, fragTexCoord);

    // Discard the pixel if it falls outside the rounded corner area.
    if (dist > 0.0f) {
        discard;
    }

    vec4 gradient = mix(vec4(1, 1, 1, 0.5), vec4(1, 1, 1, 1), fragTexCoord.y);

    vec4 top_color = adjustSaturation(texture(texture0, vec2(1, 1)), 2.0);
    // top_color = mix(top_color, vec4(1,1,1,1), 0.25);

    vec4 bottom_color = adjustSaturation(texture(texture0, vec2(0, 0)), 2.0);
    // bottom_color = mix(bottom_color, vec4(1,1,1,1), 0.25);

    vec4 o = mix(top_color, bottom_color, pow(fragTexCoord.y,1)); // mix top and bottom color base on UV to create gradient
    o += (0.9*3 - (o.x+o.y+o.z))/3.0; // X = (0.9*3 - (x+y+z))/3.0 // set the color brightness to 0.9
    o = min(vec4(1,1,1,1), o);
    o.a = mix(0.01, 1.0, pow(fragTexCoord.y, 1.0/3)); // fragTexCoord.y start from top left corner

    return o;
}

vec4 style_02()
{
    vec2 sc_uv = gl_FragCoord.xy/u_resolution.xy;

    vec2 p = (fragTexCoord - 0.5f) * rectSize;
    float dist = sdRoundedBox(p, rectSize * 0.5f, radius*1.4);
    float alpha = 1.0;
    alpha = 1.0 - smoothstep(0.0, 1.5, dist);

    float n = 6.0;
    sc_uv.y = 1-sc_uv.y;
    sc_uv.x *= n;

    float n2 = 3.0;
    sc_uv.y *= n2;

    float mix_frac = sc_uv.x - int(sc_uv.x);

    vec4 colorA = texture(texture0, vec2(int(sc_uv.x)/n, int(sc_uv.y)/n2));
    vec4 colorB = texture(texture0, vec2(min(n-(1/n*0.25), int(sc_uv.x)+1)/n, int(sc_uv.y)/n2));

    vec4 o = mix(colorA, colorB, mix_frac);


    vec4 o_bottom = mix(
        texture(texture0, vec2(int(sc_uv.x)/n, min(n2-(1/n2*0.5), int(sc_uv.y)+1)/n2)), 
        texture(texture0, vec2(min(n-(1/n*0.25), int(sc_uv.x)+1)/n, min(n2-(1/n2*0.5), int(sc_uv.y)+1)/n2)),
        mix_frac
    );

    o =  mix(o, o_bottom, sc_uv.y - int(sc_uv.y));


    o   = setBrightness(o, 0.8);
    o   = adjustSaturation(o, 2);
    // o.a = mix(0.01, 1.0, pow(fragTexCoord.y, 1.0/2.7));
    // o.a = mix(0.1, 1.0, pow(fragTexCoord.y, 1.0/(2.7*3))); // For TextureMode, don't know why the UV.y doesn't look linear
    o.a = mix(0.1, 1.0, pow(fragTexCoord.y, 1.0/(2.7*4))); // For TextureMode, don't know why the UV.y doesn't look linear

    return o * vec4(1, 1, 1, alpha);
}

void main()
{
    // finalColor = style_01();
    finalColor = style_02();
}