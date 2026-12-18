
#version 330 core

layout (location = 0) in vec3 inVertexPosition;
layout (location = 1) in vec3 inVertexNormal;
layout (location = 2) in vec2 inTextureCoordinate;

out vec3 fragmentPosition;
out vec3 fragmentVertexNormal;
out vec2 fragmentTextureCoordinate;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    // Transform vertex position into world space
    vec4 worldPosition = model * vec4(inVertexPosition, 1.0);

    fragmentPosition = vec3(worldPosition);

    // Transform normals correctly into world space
    mat3 normalMatrix = transpose(inverse(mat3(model)));

    fragmentVertexNormal = normalize(normalMatrix * inVertexNormal);

    // Pass texture coordinates
    fragmentTextureCoordinate = inTextureCoordinate;

    // Calculate final vertex position
    gl_Position = projection * view * worldPosition;
}
