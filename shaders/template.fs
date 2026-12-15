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

vec3 direction(vec3 v) {
    return v / max(length(v), EPSILON);
}

vec3 blinn_phong(vec3 normal, vec3 view_dir, vec3 light_dir, vec3 color) {
    float diffuse = dot(normal, light_dir);
    if (diffuse <= 0.0) {
        return vec3(0.0);
    }

    vec3 half_vec = normalize(light_dir + view_dir);
    float highlight = pow(max(dot(normal, half_vec), 0.0), shininess);
    return color * (ALBEDO * diffuse + specular * highlight);
}

void main() {
    vec3 normal = normalize(frag_norm);
    vec3 view_dir = normalize(view_pos - frag_pos);
    vec3 result = ambient * ALBEDO;
    result += blinn_phong(normal, view_dir, direction(-light_direction), light_color);

    vec3 to_spot = spot_position - frag_pos;
    float d = length(to_spot);
    vec3 spot_dir = direction(to_spot);
    float cosine = dot(-spot_dir, direction(spot_direction));
    float cone = smoothstep(spot_cutoff.y, spot_cutoff.x, cosine);
    float attenuation = 1.0 / (ATTENUATION_CONSTANT + ATTENUATION_LINEAR * d + ATTENUATION_QUADRATIC * d * d);
    result += cone * attenuation * blinn_phong(normal, view_dir, spot_dir, spot_color);

    out_col = vec4(pow(result, vec3(1.0 / GAMMA)), 1.0);
}
