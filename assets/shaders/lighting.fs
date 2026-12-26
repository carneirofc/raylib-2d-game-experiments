#version 330

const int MAX_LIGHTS = 32;

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec2 resolution;
uniform vec3 ambient;
uniform int lightCount;
uniform vec3 lightShape[MAX_LIGHTS];
uniform vec3 lightColor[MAX_LIGHTS];

out vec4 finalColor;

vec3 lightAt(vec2 pixel) {
    vec3 total = ambient;
    for (int i = 0; i < lightCount; ++i) {
        float reach = clamp(1.0 - distance(pixel, lightShape[i].xy) / max(lightShape[i].z, 1.0), 0.0, 1.0);
        total += 1.1 * lightColor[i] * reach * reach;
    }
    return total / (vec3(1.0) + max(total - vec3(0.6), vec3(0.0)));
}

void main() {
    vec2 pixel = vec2(fragTexCoord.x, 1.0 - fragTexCoord.y) * resolution;
    vec4 scene = texture(texture0, fragTexCoord);
    finalColor = vec4(scene.rgb * lightAt(pixel), 1.0) * fragColor;
}
