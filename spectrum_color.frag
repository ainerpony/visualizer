#version 330

in vec2 fragTexCoord;
in vec2 fragColor;

uniform sampler2D texture0;
uniform vec2 rectSize;   // 图像宽高
uniform float radius;    // 圆角半径

float sdRoundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0f)) + min(max(q.x, q.y), 0.0f) - r;
}

out vec4 finalColor;

void main()
{
    vec2 p = (fragTexCoord - 0.5f) * rectSize;
    float dist = sdRoundedBox(p, rectSize * 0.5f, radius);

    vec4 texColor = texture(texture0, fragTexCoord);

    // 如果超出圆角范围则丢弃该像素
    if (dist > 0.0f) {
        discard;
    }

    vec4 texelColor = texture2D(texture0, fragTexCoord);

    vec4 gradient = mix(vec4(1, 1, 1, 0.5), vec4(1, 1, 1, 1), fragTexCoord.y);

    finalColor = texelColor * gradient * texColor;
}