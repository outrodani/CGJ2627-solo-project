#version 460 core

in vec3 exPosition;
in vec2 exTexcoord;
in vec3 exNormal;
in vec3 exTangent;
in vec3 exBitangent;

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

uniform sampler2D normalMap;
uniform bool useNormalMap;

void main(void) {
    // Base color
    vec4 baseColor = pieceColor;

    if (useTexture) {
        baseColor = texture(diffuseTexture, exTexcoord);
    }

    // Surface normal
    vec3 N = normalize(exNormal);

    if (useNormalMap) {
        // Orthogonalize the tangent
        vec3 T = normalize(exTangent - dot(exTangent, N) * N);

        // Reconstruct the bitangent orientation
        float sign = dot(cross(N, T), exBitangent) < 0.0
                ? -1.0 : 1.0;

        vec3 B = sign * cross(N, T);

        // Tangent-to-world matrix
        mat3 TBN = mat3(T, B, N);

        // Read the normal map
        vec3 mapNormal = texture(normalMap, exTexcoord).rgb;
        mapNormal = normalize(mapNormal * 2.0 - 1.0);

        float normalStrength = 5.0;

        mapNormal.xy *= normalStrength;
        mapNormal = normalize(mapNormal);

        // Transform normal to world space
        N = normalize(TBN * mapNormal);
    }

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

    if (reflectivity > 0.0 && baseColor.a >= 1.0) {

        // Reflection direction
        vec3 R = reflect(-V, N);

        // Cubemap color
        vec3 reflectionColor = texture(cubeMap, R).rgb;

        // Gold tint for the metallic handle
        reflectionColor *= baseColor.rgb;

        // Combine lighting and reflection
        result = mix(result, reflectionColor, reflectivity);
    }

    else if (baseColor.a < 1.0) {

        // Glass reflection and refraction
        float eta = 1.0 / 1.5;

        // Normal facing the camera
        vec3 glassNormal = dot(N, V) >= 0.0 ? N : -N;

        // Reflection and refraction directions
        vec3 R = reflect(-V, glassNormal);
        vec3 T = refract(-V, glassNormal, eta);

        // Sample the cubemap
        vec3 reflectionColor = texture(cubeMap, R).rgb;
        vec3 refractionColor = texture(cubeMap, T).rgb;

        // Fresnel-Schlick approximation
        float cosTheta = max(dot(glassNormal, V), 0.0);
        float F0 = 0.04;

        float fresnel = F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);

        // Combine reflection and refraction
        result = mix(refractionColor, reflectionColor, fresnel);
    }

    FragmentColor = vec4(result, baseColor.a);
}