#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec2 texelSize;  // vec2(1.0 / width, 1.0 / height)
uniform vec2 direction;  // horizontal: vec2(1.0, 0.0), vertical: vec2(0.0, 1.0)

out vec4 finalColor;

vec4 adjustSaturation(vec4 color, float adjustment)
{
    float intensity = dot(color.rgb, vec3(0.2126, 0.7152, 0.0722));

    vec3 mixedRGB = mix(vec3(intensity), color.rgb, max(0.0, adjustment));

    return vec4(mixedRGB, color.a);
}

void main1()
{
    vec2 offset = texelSize * direction;

    vec3 result = vec3(0.0);
    int index[] = int[](0, 1, 1, 2, 2, 3, 3, 4, 4);
    float weigth[] = float[](
        0.2270270, 0.1945946, 0.1945946,
        0.1216216, 0.1216216, 0.0540540,
        0.0540540, 0.0162160, 0.0162160
    );

    for (int i = 0; i < 9; ++i) {
        result += texture(
            texture0, fragTexCoord + offset * ((i%2 == 0)?(-1*index[i]):(index[i]))
        ).rgb * weigth[i];
    }

    finalColor = vec4(result, 1.0);
}

void main()
{
    float sigma = 2.0;

    vec2 offset = texelSize * direction;

    vec3 result = vec3(0.0);
    float totalWeight = 0.0;

    const int RADIUS = 6;

    for (int i = -RADIUS; i <= RADIUS; i++)
    {
        float x = float(i);

        float weight = exp(
            -(x * x) / (2.0 * sigma * sigma)
        );

        result += texture(
            texture0,
            fragTexCoord + offset * x
        ).rgb * weight;

        totalWeight += weight;
    }

    result /= totalWeight;

    finalColor = vec4(result, 1.0);
}