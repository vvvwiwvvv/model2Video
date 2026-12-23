#version 460 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in ivec4 aBoneID;
layout(location = 4) in vec4 aBoneWeight;
layout(location = 5) in vec4 aColor;
out vec4 vColor;
out vec2 vTexCoord;
out vec3 vNormal;
uniform mat4 model;
uniform mat4 mvp;
uniform mat4 boneMatrix[256];
uniform int skinned;

void main() {
    vColor = aColor;
    vec4 pos = vec4(aPos, 1.0);
    vec3 normal = aNormal;
    if (skinned == 1) {
        float wSum = aBoneWeight.x+aBoneWeight.y+aBoneWeight.z+aBoneWeight.w;
        vec4 w = wSum > 0.0 ? aBoneWeight/wSum : vec4(1.0, 0.0, 0.0, 0.0);
        ivec4 id = clamp(aBoneID, ivec4(0), ivec4(255));
        mat4 skin = boneMatrix[id.x]*w.x+boneMatrix[id.y]*w.y+boneMatrix[id.z]*w.z+boneMatrix[id.w]*w.w;
        pos = skin*pos;
        normal = mat3(skin)*normal;
    }
    gl_Position = mvp*pos;
    vTexCoord = aTexCoord;
    vNormal = mat3(model)*normal;
}
