#version 460 core

in vec3 vNormal;
out vec4 FragColor;
uniform vec3 lightdir;
uniform vec3 basecol;
void main() {
float depth = gl_FragCoord.z; 
    FragColor = vec4((0.25+max(0.0,dot(normalize(vNormal),lightdir)))*basecol,1.0);


}
