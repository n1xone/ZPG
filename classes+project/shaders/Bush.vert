#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;

out vec3 worldPosition;
out vec3 worldNormal;

layout(location = 3) in mat4 instanceMatrix;
uniform bool useInstancing = false;

void main()
{
    mat4 model = useInstancing ? instanceMatrix : modelMatrix;
    vec4 worldPos = model * vec4(position, 1.0);

    worldPosition = worldPos.xyz;

    mat3 normalMatrix = transpose(inverse(mat3(model)));
    worldNormal = normalMatrix * normal;

    gl_Position = projectionMatrix * viewMatrix * worldPos;
}
