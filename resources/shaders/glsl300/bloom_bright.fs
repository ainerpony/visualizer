#version 330

in vec2 fragTexCoord;

uniform sampler2D texture0;
// uniform float threshold;
// uniform float knee;

out vec4 finalColor;

// Extract highlighted area
void main()
{
    float threshold = 0.72f;
    float knee = 0.15f;

    vec3 color = texture(texture0, fragTexCoord).rgb;
    float alpha = texture(texture0, fragTexCoord).a;

    float brightness = max(
        color.r,
        max(color.g, color.b)
    );

    float factor = smoothstep(
        threshold - knee,
        threshold + knee,
        brightness
    );

    vec3 glow = color * factor;
    finalColor = vec4(glow, 1.0);
}