#version 450

layout(binding = 4) uniform samplerCube environmentSampler;

layout(location = 0) in vec3 skyDirection;
layout(location = 0) out vec4 outColor;

vec3 acesToneMap(vec3 color) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

void main() {
    vec3 color = texture(environmentSampler, normalize(skyDirection)).rgb;
    color = acesToneMap(color);
    color = pow(color, vec3(1.0 / 2.2));
    outColor = vec4(color, 1.0);
}
