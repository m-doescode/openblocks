// https://learnopengl.com/In-Practice/Text-Rendering

#version 330 core

in vec2 vTex;
in float vChar;
in vec2 vTexScale;

uniform sampler2DArray fontTexture;
uniform vec3 color;

out vec4 fColor;

void main()
{    
    vec4 sampled = vec4(1.0, 1.0, 1.0, texture(fontTexture, vec3(vTex, vChar)).r);
    fColor = vec4(color, 1.0) * sampled;
    // fColor = vec4(vChar/128,1,0,1);
}  