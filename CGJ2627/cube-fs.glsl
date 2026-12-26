#version 460 core

in vec3 exPosition;
in vec2 exTexcoord;
in vec3 exNormal;

uniform vec4 pieceColor;

uniform sampler2D diffuseTexture;
uniform bool useTexture;

// Light
uniform vec3 lightPos;
uniform vec3 lightColor;

// Camera
uniform vec3 viewPos;

out vec4 FragmentColor;

void main(void) {
    // Base color
    vec4 baseColor = pieceColor;

    if (useTexture) {
        baseColor = texture(diffuseTexture, exTexcoord);
    }

    // Surface normal
    vec3 N = normalize(exNormal);

    // Direction from fragment to light
    vec3 L = normalize(lightPos - exPosition);

    // Direction from fragment to camera
    vec3 V = normalize(viewPos - exPosition);

    // Ambient
    float ka = 0.2;
    vec3 ambient = ka * lightColor;

    // Diffuse (Lambert)
    float kd = 0.8;
    float NdotL = max(dot(N, L), 0.0);
    vec3 diffuse = kd * NdotL * lightColor;

    // Specular (Blinn-Phong)
    float ks = 0.4;
    float shininess = 32.0;

    vec3 specular = vec3(0.0);

    if (NdotL > 0.0) {
        vec3 H = normalize(L + V);
        float NdotH = max(dot(N, H), 0.0);

        specular = ks * pow(NdotH, shininess) * lightColor;
    }

    // Final color
    vec3 result =
        (ambient + diffuse) * baseColor.rgb
        + specular;

    FragmentColor = vec4(result, baseColor.a);
}
