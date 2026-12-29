#version 460 core

layout(location = 1) in vec3 inPosition;
layout(location = 2) in vec3 inNormal;
layout(location = 3) in vec2 inTexcoord;
layout(location = 4) in vec3 inTangent;
layout(location = 5) in vec3 inBitangent;

out vec3 exPosition;
out vec2 exTexcoord;
out vec3 exNormal;
out vec3 exTangent;
out vec3 exBitangent;

uniform mat4 ModelMatrix;

uniform Camera {
   mat4 ViewMatrix;
   mat4 ProjectionMatrix;
};

void main(void)
{
	vec4 MCPosition = vec4(inPosition, 1.0);
	exPosition = vec3(ModelMatrix * MCPosition);
	exTexcoord = inTexcoord;
	exNormal = mat3(transpose(inverse(ModelMatrix))) * inNormal;
	exTangent = mat3(ModelMatrix) * inTangent;
	exBitangent = mat3(ModelMatrix) * inBitangent;

	gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * MCPosition;
}
