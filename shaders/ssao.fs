#version 330 core

in vec2 uv;
in vec3 normal;
in vec2 view_ray;
out vec4 out_col;

const int SCENE_PASS = 0;
const int SSAO_PASS = 1;
const int MAX_SAMPLES = 64;
const int TILE_SIZE = 4;
const float SAMPLE_RADIUS = 1.5;
const float BIAS = 0.01;
const float AMBIENT = 0.3;
const float GAMMA = 2.2;

uniform int pass;
uniform sampler2D color_map;
uniform sampler2D depth_map;
uniform sampler2D ao_map;
uniform mat4 projection;
uniform vec3 kernel[MAX_SAMPLES];
uniform int sample_count;
uniform int filter_radius;
uniform float depth_threshold;
uniform bool enabled;
uniform bool debug_ao;

float view_depth(float depth) {
    float ndc_z = depth * 2.0 - 1.0;
    return projection[3][2] / (ndc_z + projection[2][2]);
}

mat3 sample_basis(vec3 surface_normal) {
    ivec2 pixel = ivec2(gl_FragCoord.xy) % TILE_SIZE;
    int index = pixel.y * TILE_SIZE + pixel.x;

    vec3 tangent = normalize(cross(surface_normal, kernel[index]));
    vec3 bitangent = cross(surface_normal, tangent);
    return mat3(tangent, bitangent, surface_normal);
}

float occlusion() {
    float raw_depth = texture(depth_map, uv).r;
    float depth = view_depth(raw_depth);
    vec3 position = vec3(view_ray, -1.0) * depth;
    vec3 surface_normal = normalize(cross(dFdx(position), dFdy(position)));
    if (raw_depth == 1.0) {
        return 1.0;
    }

    mat3 basis = sample_basis(surface_normal);
    float blocked = 0.0;
    for (int i = 0; i < sample_count; ++i) {
        float fraction = (float(i) + 0.5) / float(sample_count);
        int index = int(fraction * MAX_SAMPLES);
        vec3 offset = kernel[index];
        offset.z = abs(offset.z);
        vec3 sample_position = position + basis * offset;

        vec4 clip = projection * vec4(sample_position, 1.0);
        if (clip.w <= 0.0 || abs(clip.x) > clip.w || abs(clip.y) > clip.w) {
            continue;
        }

        vec2 sample_uv = clip.xy / clip.w * 0.5 + 0.5;
        float scene_depth = view_depth(textureLod(depth_map, sample_uv, 0.0).r);
        float sample_depth = -sample_position.z;
        if (abs(depth - scene_depth) < SAMPLE_RADIUS && sample_depth >= scene_depth + BIAS) {
            blocked += 1.0;
        }
    }

    float ao = 1.0 - blocked / float(sample_count);
    return ao * ao;
}

float filtered_ao(float depth) {
    if (filter_radius == 0) {
        return texture(ao_map, uv).r;
    }

    vec2 pixel_size = 1.0 / vec2(textureSize(ao_map, 0));
    float total = 0.0;
    float weight_sum = 0.0;
    for (int y = -filter_radius; y <= filter_radius; ++y) {
        for (int x = -filter_radius; x <= filter_radius; ++x) {
            vec2 neighbor_uv = uv + vec2(x, y) * pixel_size;
            float neighbor_depth = view_depth(texture(depth_map, neighbor_uv).r);
            float difference = abs(depth - neighbor_depth);
            float weight = 1.0 - smoothstep(0.0, depth_threshold, difference);
            if (abs(x) == filter_radius) {
                weight *= 0.5;
            }
            if (abs(y) == filter_radius) {
                weight *= 0.5;
            }

            total += texture(ao_map, neighbor_uv).r * weight;
            weight_sum += weight;
        }
    }
    return total / weight_sum;
}

vec4 scene_color() {
    vec4 albedo = texture(color_map, uv);
    if (albedo.a < 0.5) {
        discard;
    }

    vec3 light_dir = normalize(vec3(0.5, 1.0, 0.5));
    float diffuse = max(dot(normalize(normal), light_dir), 0.0);
    return vec4(albedo.rgb, diffuse);
}

vec4 total_color() {
    float depth = texture(depth_map, uv).r;
    if (depth == 1.0) {
        return vec4(1.0);
    }

    float ao = 1.0;
    if (enabled || debug_ao) {
        ao = filtered_ao(view_depth(depth));
    }
    if (debug_ao) {
        return vec4(vec3(ao), 1.0);
    }

    vec4 scene = texture(color_map, uv);
    float diffuse = scene.a;
    vec3 color = scene.rgb * (AMBIENT * ao + diffuse);
    return vec4(pow(color, vec3(1.0 / GAMMA)), 1.0);
}

void main() {
    if (pass == SCENE_PASS) {
        out_col = scene_color();
    } else if (pass == SSAO_PASS) {
        out_col = vec4(occlusion());
    } else {
        out_col = total_color();
    }
}
