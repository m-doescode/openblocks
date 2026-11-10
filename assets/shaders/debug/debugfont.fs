#version 330 core

in vec2 vTex;
in vec2 vAtlasPos;

uniform sampler2D fontTexture;

out vec4 fColor;

// Main

void main() {
   vec4 color = texture(fontTexture, vAtlasPos + vTex);
   fColor = vec3(color) == vec3(0, 0, 0) ? vec4(0, 0, 0, 0) : color;
}