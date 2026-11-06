#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec2 rectSize;   // Image width and height
uniform float radius;    // Corner radius

out vec4 finalColor;

float sdRoundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0f)) + min(max(q.x, q.y), 0.0f) - r;
}


void main()
{
    vec2 p = (fragTexCoord - 0.5f) * rectSize;
    float dist = sdRoundedBox(p, rectSize * 0.5f, radius);

    vec4 texColor = texture(texture0, fragTexCoord);

    // Discard the pixel if it falls outside the rounded corner area.
    if (dist > 0.0f) {
        discard;
    }

    vec4 gradient = mix(vec4(1, 1, 1, 0.5), vec4(1, 1, 1, 1), fragTexCoord.y);

    finalColor = gradient * texColor;
}