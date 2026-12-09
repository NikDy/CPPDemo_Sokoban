#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;   // нормаль грани, октаэдрическая упаковка
in vec4 vertexColor;      // alpha: 0.75 верх, 0.25 низ, 1.0 без толщины
uniform mat4 mvp;
uniform float paperThickness;  

out vec3 fragPos;
out vec4 fragColor;

vec3 octDecode(vec2 e) {
    vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) *
               vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return normalize(n);
}

void main() {
    vec3 pos = vertexPosition;
    float side = vertexColor.a - 0.5;           // +0.25 верх, -0.25 низ
    if (abs(side) < 0.4)
        pos += octDecode(vertexTexCoord) * side * 4.0 * paperThickness;

    fragPos = pos;
    fragColor = vec4(vertexColor.rgb, 1.0);
    gl_Position = mvp * vec4(pos, 1.0);
}