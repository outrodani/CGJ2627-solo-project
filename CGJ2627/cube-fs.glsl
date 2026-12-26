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

uniform float ka;
uniform float kd;
uniform float ks;
uniform float shininess;
uniform float reflectivity;
uniform samplerCube cubeMap;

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

    vec3 ambient = ka * lightColor;

    float NdotL = max(dot(N, L), 0.0);
    vec3 diffuse = kd * NdotL * lightColor;

    vec3 specular = vec3(0.0);

    if (NdotL > 0.0) {
        vec3 H = normalize(L + V);
        float NdotH = max(dot(N, H), 0.0);

        specular = ks * pow(NdotH, shininess) * lightColor;
    }

    // Final color
    vec3 result = (ambient + diffuse) * baseColor.rgb + specular;

    // Environment reflection
    if (reflectivity > 0.0) {

        // Reflection direction
        vec3 R = reflect(-V, N);

        // Cubemap color
        vec3 reflectionColor = texture(cubeMap, R).rgb;

        // Gold tint for the metallic handle
        if (baseColor.a >= 1.0) {
            reflectionColor *= baseColor.rgb;
        }

        // Combine lighting and reflection
        result = mix(result, reflectionColor, reflectivity);
    }

    FragmentColor = vec4(result, baseColor.a);
}
