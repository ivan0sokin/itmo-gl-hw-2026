#version 330 core

layout(location=0) in vec3 norm;
layout(location=1) in vec3 pos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 trs;
uniform float morph;

out vec3 frag_norm;
out vec3 frag_pos;

const float NORMAL_STEP = 1e-3;

vec3 morph_position(vec3 p) {
    vec3 q = p * p;
    vec3 sphere = p * sqrt(1.0 - 0.5 * (q.yzx + q.zxy) + q.yzx * q.zxy / 3.0);
    return mix(p, sphere, morph);
}

void main() {
    vec3 p = vec3(trs * vec4(pos, 1.0));
    vec3 n = mat3(trs) * norm;
    vec3 axis = abs(n.x) < abs(n.y) ? vec3(1, 0, 0) : vec3(0, 1, 0);
    vec3 u = normalize(cross(axis, n)) * NORMAL_STEP;
    vec3 v = cross(n, u);
    vec3 du = morph_position(p + u) - morph_position(p - u);
    vec3 dv = morph_position(p + v) - morph_position(p - v);

    frag_norm = mat3(model) * normalize(cross(du, dv));
    frag_pos = vec3(model * vec4(morph_position(p), 1.0));
    gl_Position = projection * view * vec4(frag_pos, 1.0);
}
