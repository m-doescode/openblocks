// https://learnopengl.com/In-Practice/Text-Rendering

#version 330 core
in vec2 TexCoords;
out vec4 color;

uniform sampler2DArray text;
uniform int index;
uniform vec2 texScale;
uniform vec3 textColor;

void main()
{    
    vec4 sampled = vec4(1.0, 1.0, 1.0, texture(text, vec3(TexCoords * texScale, index)).r);
    color = vec4(textColor, 1.0) * sampled;
}  