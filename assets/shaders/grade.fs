#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform float rewind;
uniform float danger;
uniform float seconds;

out vec4 finalColor;

vec3 sampleSplit(vec2 uv, float split) {
    return vec3(texture(texture0, uv + vec2(split, 0.0)).r,
                texture(texture0, uv).g,
                texture(texture0, uv - vec2(split, 0.0)).b);
}

void main() {
    vec2 uv = fragTexCoord;
    uv.x += rewind * 0.004 * sin(uv.y * 60.0 + seconds * 24.0);

    vec3 color = sampleSplit(uv, rewind * 0.0035);
    float luma = dot(color, vec3(0.299, 0.587, 0.114));
    vec3 memory = luma * vec3(0.75, 0.95, 1.35) + vec3(0.02, 0.04, 0.10);
    color = mix(color, memory, rewind * 0.75);
    color *= 1.0 - rewind * 0.12 * step(0.5, fract(gl_FragCoord.y / 6.0));

    float edge = smoothstep(0.35, 0.85, distance(fragTexCoord, vec2(0.5)));
    float pulse = 0.65 + 0.35 * sin(seconds * 6.0);
    color = mix(color, vec3(0.75, 0.05, 0.12), edge * danger * pulse * 0.7);

    finalColor = vec4(color, 1.0) * fragColor;
}
