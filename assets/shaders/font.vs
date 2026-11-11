// https://learnopengl.com/In-Practice/Text-Rendering

#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in float aChar;
layout (location = 2) in vec2 aOff;
layout (location = 3) in vec2 aSize;
layout (location = 4) in vec2 aTexScale;

out vec2 vTex;
out float vChar;
out vec2 vTexScale;

uniform mat4 projection;

void main()
{
    gl_Position = projection * vec4(aPos * aSize + aOff, 0, 1.0);
    vTex = vec2(aPos.x, 1-aPos.y); // aPos is {0,1} anyway
    vChar = aChar;
    vTexScale = aTexScale;
}