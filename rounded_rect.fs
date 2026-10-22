#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

out vec4 finalColor; // or: int finalColor;

uniform sampler2D texture0;
uniform vec2 rectSize;   // 图像宽高
uniform float radius;    // 圆角半径

// 计算点到圆角矩形边界的符号距离函数 (SDF)
float sdRoundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0f)) + min(max(q.x, q.y), 0.0f) - r;
}

void main() {
    vec2 p = (fragTexCoord - 0.5f) * rectSize;
    float dist = sdRoundedBox(p, rectSize * 0.5f, radius);

    vec4 texColor = texture(texture0, fragTexCoord);

    // 如果超出圆角范围则丢弃该像素
    if (dist > 0.0f) {
        discard;
    }

    // gl_FragColor = texColor * fragColor;
    finalColor = texColor * fragColor;
}