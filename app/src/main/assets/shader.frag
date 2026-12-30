#version 300 es
precision highp float;

in vec3 vWorld;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uLightDir;
uniform mat4 uCube;    // the cube's rotation
uniform bool uIsFloor;

out vec4 fragColor;

const int SAMPLES = 32;
const float LIGHT_SIZE = 0.18;  // bigger = wider penumbra

// Does a ray from o towards d hit the cube (-0.5..0.5)?
bool hitsCube(vec3 o, vec3 d) {
    vec3 t0 = (vec3(-0.5) - o) / d;
    vec3 t1 = (vec3( 0.5) - o) / d;
    vec3 lo = min(t0, t1);
    vec3 hi = max(t0, t1);
    float enter = max(max(lo.x, lo.y), lo.z);
    float leave = min(min(hi.x, hi.y), hi.z);
    return leave > max(enter, 0.0);
}

// Fraction of the light's disc visible from p: 0 = umbra, 1 = fully lit
float visibility(vec3 p, vec3 l) {
    vec3 side = normalize(cross(l, vec3(0.0, 1.0, 0.0)));
    vec3 up = cross(side, l);
    mat3 toCube = transpose(mat3(uCube));
    vec3 o = toCube * p;
    float lit = 0.0;
    // turn the sample pattern differently per pixel to hide banding
    float turn = 6.2831853 * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    for (int i = 0; i < SAMPLES; ++i) {
        float r = sqrt((float(i) + 0.5) / float(SAMPLES)) * LIGHT_SIZE;
        float a = float(i) * 2.39996 + turn;  // golden angle spreads the samples
        vec3 dir = normalize(l + side * (r * cos(a)) + up * (r * sin(a)));
        if (!hitsCube(o, toCube * dir)) lit += 1.0;
    }
    return lit / float(SAMPLES);
}

void main() {
    vec3 n = normalize(vNormal);
    vec3 l = normalize(uLightDir);
    float diffuse = max(dot(n, l), 0.0);
    float ambient = 0.25;
    float shadow = uIsFloor ? visibility(vWorld, l) : 1.0;
    fragColor = vec4(vColor * (ambient + diffuse * 0.85 * shadow), 1.0);
}
