#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTex;
layout (location = 2) in vec2 aOff;
layout (location = 3) in vec2 aAtlasPos;

uniform mat4 projection;

out vec2 vTex;
out vec2 vAtlasPos;

void main()
{
    gl_Position = projection * vec4((aPos + vec3(aOff, 0)), 1.0);
    vTex = aTex;
    vAtlasPos = aAtlasPos;
}
