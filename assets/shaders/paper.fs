#version 330

#define MAX_BOXES 64

in vec3 fragPos;
in vec4 fragColor;
out vec4 finalColor;

uniform int boxCount;
uniform vec3 boxCenter[MAX_BOXES];
uniform vec3 boxHalf[MAX_BOXES];

uniform mat4 lightVP;
uniform sampler2D shadowMap;

const vec3  SUN                 = vec3(-0.5, 1.0, 0.45);   // как в RenderSystem
const float GRAIN               = 60.0;     // больше = мельче
const float BUMP                = 0.004;    // сила рельефа
const float SHADOW_BIAS         = 0.0006;   // смещение глубины
const float SHADOW_NORMAL_SHIFT = 0.03;     // сдвиг точки вдоль нормали
const float SHADOW_SOFTNESS     = 2.0;      // радиус размытия в текселях

float hash(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.zyx + 31.32);
    return fract((p.x + p.y) * p.z);
}

float noise(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(
        mix(mix(hash(i),               hash(i + vec3(1,0,0)), f.x),
            mix(hash(i + vec3(0,1,0)), hash(i + vec3(1,1,0)), f.x), f.y),
        mix(mix(hash(i + vec3(0,0,1)), hash(i + vec3(1,0,1)), f.x),
            mix(hash(i + vec3(0,1,1)), hash(i + vec3(1,1,1)), f.x), f.y),
        f.z);
}

float height(vec3 p) {
    return 0.7 * noise(p * GRAIN)
         + 0.3 * noise(p * vec3(GRAIN * 0.3, GRAIN, GRAIN * 0.6));
}

vec3 bumpNormal(vec3 p, vec3 n) {
    float e = 0.5 / GRAIN;
    vec3 g = vec3(
        height(p + vec3(e,0,0)) - height(p - vec3(e,0,0)),
        height(p + vec3(0,e,0)) - height(p - vec3(0,e,0)),
        height(p + vec3(0,0,e)) - height(p - vec3(0,0,e))) / (2.0 * e);
    g -= n * dot(g, n);
    return normalize(n - g * BUMP);
}

float sdBox(vec3 p, vec3 h) {
    vec3 q = abs(p) - h;
    return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0);
}

// доля света, дошедшая до точки: сравнение с картой глубины солнца
float shadowFactor(vec3 p, vec3 n) {
    vec4 lp = lightVP * vec4(p + n * SHADOW_NORMAL_SHIFT, 1.0);
    vec3 c = lp.xyz / lp.w * 0.5 + 0.5;
    if (c.z > 1.0 || c.x < 0.0 || c.x > 1.0 || c.y < 0.0 || c.y > 1.0) return 1.0;

    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float lit = 0.0;
    for (int x = -2; x <= 2; ++x)
        for (int y = -2; y <= 2; ++y) {
            float d = texture(shadowMap, c.xy + vec2(x, y) * texel * SHADOW_SOFTNESS).r;
            lit += (c.z - SHADOW_BIAS <= d) ? 1.0 : 0.0;
        }
    return lit / 25.0;
}

float occlusion(vec3 p, vec3 n) {
    const float R = 0.3;
    float ao = 1.0;
    for (int i = 0; i < boxCount; ++i) {
        if (sdBox(p - boxCenter[i], boxHalf[i]) < -0.001 && p.y > 0.05) continue;
        float d = sdBox(p + n * R - boxCenter[i], boxHalf[i]);
        ao *= 1.0 - 0.45 * clamp(1.0 - d / R, 0.0, 1.0);
    }
    return ao;
}

void main() {
    vec3 geom = normalize(cross(dFdx(fragPos), dFdy(fragPos)));
    vec3 n = bumpNormal(fragPos, geom);
    vec3 L = normalize(SUN);

    float diffuse = max(dot(n, L), 0.0);
    float shadow = dot(geom, L) > 0.0 ? shadowFactor(fragPos, geom) : 0.0;
    float ao = occlusion(fragPos, geom);

    vec3 sky = mix(vec3(0.40, 0.36, 0.34), vec3(0.58, 0.62, 0.70), n.y * 0.5 + 0.5);
    vec3 light = sky * ao + vec3(0.68, 0.62, 0.52) * diffuse * shadow;

    float tint = 1.0 + 0.07 * (height(fragPos) - 0.5);
    finalColor = vec4(fragColor.rgb * light * tint * 0.9, fragColor.a);
}