#version 460 core

in vec2 vTexCoord;
in vec3 vNormal;
out vec4 FragColor;

uniform vec3 lightdir;
uniform vec3 basecol;
uniform sampler2D textureSampler;
uniform bool hasTexture; 

void main() {
    float coladd = 0.25 + max(0.0, dot(normalize(vNormal), normalize(lightdir)));
    vec3 albedo = hasTexture //fallback if no textures
        ? texture(textureSampler, vTexCoord).rgb
        : basecol;
    FragColor = vec4(coladd * albedo, 1.0);
}
