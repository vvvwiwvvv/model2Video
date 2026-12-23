#version 460 core

in vec2 vTexCoord;
in vec3 vNormal;
out vec4 FragColor;
in vec4 vColor;
uniform vec3 lightdir;
uniform vec4 basecol;
uniform sampler2D textureSampler;
uniform bool hasTexture; 
uniform int shadow;
uniform vec3 lightcol;
uniform bool unlit;
uniform vec3 emissive;

void main() {
  float coladd = (shadow==1) ?  (0.25f + max(0.0, dot(normalize(vNormal), normalize(lightdir)))) : 1.f;
  vec4 albedo = hasTexture ? texture(textureSampler, vTexCoord).rgba*vColor : basecol*vColor; //fallback if no textures 
  if (albedo.a < 0.01){
    discard;
  }
  //multiply only rgb by opacity
  FragColor = vec4(pow(pow(unlit ? albedo.rgb : coladd * albedo.rgb + albedo.rgb * lightcol, vec3(2.2)) + emissive, vec3(1.0 / 2.2)),albedo.a);
}
