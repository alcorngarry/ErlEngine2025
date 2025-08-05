#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;

out vec2 texCoord;
out vec3 Normal;
out vec3 FragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    vec4 worldPos = model * vec4(aPos, 1.0);
    vec3 worldNormal = mat3(transpose(model)) * aNormal;

    texCoord = aTexCoords;
    FragPos = vec3(worldPos);
    Normal = normalize(worldNormal);

    gl_Position = projection * view * worldPos;
}
