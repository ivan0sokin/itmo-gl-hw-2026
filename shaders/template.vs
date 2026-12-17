#version 330 core

layout(location=0) in vec3 vertex_normal;
layout(location=1) in vec3 position;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 trs;
uniform float morph;

out vec3 frag_norm;
out vec3 frag_pos;

const float NORMAL_STEP = 1e-3;

vec3 morph_position(vec3 cube) {
    float x2 = cube.x * cube.x;
    float y2 = cube.y * cube.y;
    float z2 = cube.z * cube.z;

    vec3 sphere;
    sphere.x = cube.x * sqrt(1.0 - (y2 + z2) / 2.0 + y2 * z2 / 3.0);
    sphere.y = cube.y * sqrt(1.0 - (z2 + x2) / 2.0 + z2 * x2 / 3.0);
    sphere.z = cube.z * sqrt(1.0 - (x2 + y2) / 2.0 + x2 * y2 / 3.0);

    return mix(cube, sphere, morph);
}

vec3 morph_normal(vec3 point, vec3 normal) {
    vec3 axis = vec3(0.0, 1.0, 0.0);
    if (abs(normal.x) < abs(normal.y)) {
        axis = vec3(1.0, 0.0, 0.0);
    }

    vec3 step_u = normalize(cross(axis, normal)) * NORMAL_STEP;
    vec3 step_v = cross(normal, step_u);

    vec3 tangent_u = morph_position(point + step_u) - morph_position(point - step_u);
    vec3 tangent_v = morph_position(point + step_v) - morph_position(point - step_v);
    return normalize(cross(tangent_u, tangent_v));
}

void main() {
    vec3 point = vec3(trs * vec4(position, 1.0));
    vec3 normal = mat3(trs) * vertex_normal;

    frag_pos = vec3(model * vec4(morph_position(point), 1.0));
    frag_norm = mat3(model) * morph_normal(point, normal);
    gl_Position = projection * view * vec4(frag_pos, 1.0);
}
