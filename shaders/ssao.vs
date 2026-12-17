#version 330 core

layout(location=0) in vec3 vertex_normal;
layout(location=1) in vec3 position;
layout(location=3) in vec2 texcoord;

uniform int pass;
uniform mat4 trs;
uniform mat4 view;
uniform mat4 projection;

out vec2 uv;
out vec3 normal;
out vec2 view_ray;

const int SCENE_PASS = 0;
const vec2 TEXTURE_COORDINATES[3] = vec2[](
    vec2(0.0, 0.0),
    vec2(2.0, 0.0),
    vec2(0.0, 2.0)
);

void main() {
    if (pass == SCENE_PASS) {
        uv = texcoord;
        normal = mat3(trs) * vertex_normal;
        gl_Position = projection * view * trs * vec4(position, 1.0);
    } else {
        uv = TEXTURE_COORDINATES[gl_VertexID];
        vec2 screen_position = uv * 2.0 - 1.0;
        gl_Position = vec4(screen_position, 0.0, 1.0);

        view_ray.x = screen_position.x / projection[0][0];
        view_ray.y = screen_position.y / projection[1][1];
    }
}
