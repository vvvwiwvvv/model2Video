#version 460 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
out vec2 vTexCoord;
out vec3 vNormal;
uniform mat4 model; 
uniform mat4 mvp;
void main() {
    gl_Position = mvp * vec4(aPos, 1.0);
    vTexCoord=aTexCoord;
    vNormal=mat3(transpose(inverse(model)))*aNormal;
}
