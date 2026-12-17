#version 330 core

in vec3 frag_norm;
in vec3 frag_pos;

uniform vec3 view_pos;
uniform float ambient;
uniform float specular;
uniform float shininess;

uniform vec3 light_direction;
uniform vec3 light_color;
uniform vec3 spot_position;
uniform vec3 spot_direction;
uniform vec3 spot_color;
uniform vec2 spot_cutoff;

out vec4 out_col;

const float EPSILON = 1e-6;
const float GAMMA = 2.2;
const vec3 ALBEDO = vec3(0.5);

const float ATTENUATION_CONSTANT = 1.0;
const float ATTENUATION_LINEAR = 0.7;
const float ATTENUATION_QUADRATIC = 1.8;

vec3 safe_normalize(vec3 v) {
    return v / max(length(v), EPSILON);
}

vec3 blinn_phong(vec3 normal, vec3 view_dir, vec3 light_dir, vec3 light) {
    float diffuse = dot(normal, light_dir);
    if (diffuse <= 0.0) {
        return vec3(0.0);
    }

    vec3 halfway = normalize(light_dir + view_dir);
    float highlight = max(dot(normal, halfway), 0.0);
    float reflection = specular * pow(highlight, shininess);

    return light * (ALBEDO * diffuse + reflection);
}

vec3 spotlight(vec3 normal, vec3 view_dir) {
    vec3 to_light = spot_position - frag_pos;
    vec3 light_dir = safe_normalize(to_light);
    float cosine = dot(-light_dir, safe_normalize(spot_direction));
    float cone = smoothstep(spot_cutoff.y, spot_cutoff.x, cosine);

    float d = length(to_light);
    float attenuation = 1.0 / (ATTENUATION_CONSTANT + ATTENUATION_LINEAR * d + ATTENUATION_QUADRATIC * d * d);

    return cone * attenuation * blinn_phong(normal, view_dir, light_dir, spot_color);
}

void main() {
    vec3 normal = normalize(frag_norm);
    vec3 view_dir = normalize(view_pos - frag_pos);
    vec3 light_dir = safe_normalize(-light_direction);

    vec3 color = ambient * ALBEDO;
    color += blinn_phong(normal, view_dir, light_dir, light_color);
    color += spotlight(normal, view_dir);

    out_col = vec4(pow(color, vec3(1.0 / GAMMA)), 1.0);
}
