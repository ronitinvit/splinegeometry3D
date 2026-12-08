#version 330 core

in vec2 vTexCoord;

uniform sampler2D uTexture;
uniform vec4 uColor;
uniform int uUseTexture;

out vec4 FragColor;

void main() {
    if (uUseTexture != 0) {
        vec4 texSample = texture(uTexture, vTexCoord);
        FragColor = texSample * uColor;
    } else {
        FragColor = uColor;
    }
}

