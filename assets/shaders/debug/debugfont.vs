#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec3 vPos;
out vec2 vTexCoord;
void main()
{
    gl_Position = vec4(aPos, 1.0);
    vPos = aPos;
    vTexCoord = aTexCoord;
}
