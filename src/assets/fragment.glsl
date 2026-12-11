#version 460 core

in vec3 vNormal;
out vec4 FragColor;
void main() {
float depth = gl_FragCoord.z; 
    vec3 basecol =vec3(0.2, 0.6, 0.9);
    vec3 lightdir=normalize(vec3(0.5, 1.0, 0.8));
    FragColor = vec4((0.25+max(0.0,dot(normalize(vNormal),lightdir)))*basecol,1.0);


}
