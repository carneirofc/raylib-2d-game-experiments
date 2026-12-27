#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec2 resolution;

out vec4 finalColor;

vec2 bulge(vec2 uv) {
    vec2 centered = uv * 2.0 - 1.0;
    centered *= 1.0 + 0.045 * dot(centered.yx, centered.yx);
    return centered * 0.5 + 0.5;
}

void main() {
    vec2 uv = bulge(fragTexCoord);
    vec2 inside = step(vec2(0.0), uv) * step(uv, vec2(1.0));
    float split = 1.2 / resolution.x;
    vec3 color = vec3(texture(texture0, uv + vec2(split, 0.0)).r,
                      texture(texture0, uv).g,
                      texture(texture0, uv - vec2(split, 0.0)).b);

    float scanline = 0.88 + 0.12 * sin(uv.y * resolution.y * 3.14159 * 0.5);
    float vignette = 1.0 - 0.45 * smoothstep(0.45, 0.95, distance(uv, vec2(0.5)) * 1.2);
    finalColor = vec4(color * scanline * vignette * inside.x * inside.y * 1.08, 1.0) * fragColor;
}
