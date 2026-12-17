#version 460 core

in vec2 vTexCoord;
in vec3 vNormal;
out vec4 FragColor;

uniform vec3 lightdir;
uniform vec4 basecol;
uniform sampler2D textureSampler;
uniform bool hasTexture; 
uniform int shadow;
uniform vec3 lightcol;

void main() {
  float coladd;
  if (shadow==1){
    coladd = 0.25 + max(0.0, dot(normalize(vNormal), normalize(lightdir)));
  }
  else{
    coladd=1.0; 
  }
    vec4 albedo = hasTexture ? //fallback if no textures
        texture(textureSampler, vTexCoord).rgba
        : basecol;
    //multiply only rgb by opacity
    FragColor = vec4(coladd * albedo.rgb+albedo.rgb * lightcol,albedo.a);
}
