#version 460 core

in vec3 exPosition;
in vec2 exTexcoord;
in vec3 exNormal;

uniform vec4 pieceColor;

uniform sampler2D diffuseTexture;
uniform bool useTexture;

out vec4 FragmentColor;

vec3 constantColor(void) {
    return vec3(0.5);
}

vec3 positionColor(void) {
    return (exPosition + vec3(1.0)) * 0.5;
}

vec3 uvColor(void) {
    return vec3(exTexcoord, 0.0);
}

vec3 normalColor(void) {
    return (exNormal + vec3(1.0)) * 0.5;
}

vec3 diffuseColor(void) {
    vec3 N = normalize(exNormal);
    vec3 direction = normalize(vec3(1.0, 0.5, 0.25));
    float intensity = max(dot(direction, N), 0.0);
    return vec3(intensity);
}

void main(void) {
    vec3 N = normalize(exNormal);

    vec3 skyDir = normalize(vec3(-0.4, -0.9, 0.25));
    float alpha = 0.5 + 0.5 * dot(N, skyDir);

    vec4 baseColor = pieceColor;

    if (useTexture) {
        baseColor = texture(diffuseTexture, exTexcoord);
    }

    vec3 sky = baseColor.rgb;
    vec3 ground = 0.6 * baseColor.rgb;

    FragmentColor = vec4(alpha * sky + (1.0 - alpha) * ground, baseColor.a);
}
