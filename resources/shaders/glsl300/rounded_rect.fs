#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

out vec4 finalColor; // or: int finalColor;

uniform sampler2D texture0;
uniform vec2 rectSize;   // Image width and height
uniform float radius;    // Corner radius

float sdRoundedBox(vec2 p, vec2 b, float r)
{
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0f)) + min(max(q.x, q.y), 0.0f) - r;
}

void main()
{
    vec2 p = (fragTexCoord - 0.5f) * rectSize;
    float dist = sdRoundedBox(p, rectSize * 0.5f, radius);

    vec4 texColor = texture(texture0, fragTexCoord);

    float alpha = 1.0 - smoothstep(-1.5, 1.5, dist);

    finalColor = texColor * vec4(1, 1, 1, alpha);

    if (dist > -2 && dist <= 1.0)
        finalColor = mix(texColor, vec4(vec3(1), alpha), 0.5*texColor.a*smoothstep(-6.0+2, 3.0, dist)) * vec4(vec3(1), alpha);
}