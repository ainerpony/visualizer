#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;     // origin scene
uniform sampler2D bloomTexture; // blur scene
uniform vec4 colDiffuse;
uniform float bloomStrength;  // Bloom strength, about 0.4 ~ 1.2

out vec4 finalColor;

void main1() {
    vec4 baseColor = texture(texture0, fragTexCoord) * colDiffuse;
    vec3 bloomColor = texture(bloomTexture, fragTexCoord).rgb * bloomStrength;

    finalColor = vec4(baseColor.rgb + bloomColor, baseColor.a);
}

void main()
{
    vec3 scene = texture(
        texture0, fragTexCoord
    ).rgb;

    vec3 bloom = texture(
        bloomTexture, fragTexCoord
    ).rgb;

    vec3 result = scene + bloom * bloomStrength;

    finalColor = vec4(
        clamp(result, 0.0, 1.0),
        1.0
    );
}