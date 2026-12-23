#version 460 core
in vec2 uv;
out vec4 FragColor;
uniform sampler2D sceneTex, depthTex, bloomTex, aoTex; 
uniform int mode;
uniform float aoStrength, aoRadius, projScale, glowStrength, glowThreshold;

const int SAMPLES = 12;

float dist(vec2 p) {
  float z = texture(depthTex, p).r * 2.0 - 1.0;
  return 20.0 / (100.1 - z * 99.9);
}
void main() {
  vec2 px = 1.0 / vec2(textureSize(sceneTex, 0));
  if (mode == 0) {
    float ao = 1.0;
    if (aoStrength > 0.0 && texture(depthTex, uv).r < 1.0) {
      float d = dist(uv), occ = 0.0;
      float r = aoRadius * projScale / d;
      float spin = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) * 6.2832;
      for (int i = 0; i < SAMPLES; i++) {
        float a = spin + float(i) * 2.39996;
        vec2 o = vec2(cos(a), sin(a)) * r * (float(i + 1) / float(SAMPLES)) * px;
        float diff = d - 0.5 * (dist(uv + o) + dist(uv - o));
        occ += smoothstep(0.003, aoRadius * 0.5, diff) *(1.0 - smoothstep(aoRadius, aoRadius * 2.0, diff));
      }
      ao = clamp(1.0 - aoStrength * occ / float(SAMPLES), 0.0, 1.0);
    }
    FragColor = vec4(ao, ao, ao, 1.0);
  }
  else if (mode == 3) {
    vec3 sum = vec3(0.0);
    float weight = 0.0;
    float depthC = dist(uv);
    for (int x = -3; x <= 3; x++) {
      for (int y = -3; y <= 3; y++) {
        vec2 suv = uv + vec2(float(x), float(y)) * px;
        float depthS = dist(suv);
        float w = exp(-pow((depthS - depthC) / max(depthC, 0.001) * 5.0, 2.0));
        w *= exp(-float(x * x + y * y) / 8.0);
        sum += texture(sceneTex, suv).rgb * w;
        weight += w;
      }
    }
    vec3 blurred = sum / max(weight, 0.0001);
    FragColor = vec4(blurred.r, blurred.r, blurred.r, 1.0);
  }
  else if (mode == 1) {
    vec4 c = texture(sceneTex, uv);
    float b = max(c.r, max(c.g, c.b));
    c.rgb *= smoothstep(glowThreshold, glowThreshold + 0.2, b);
    c.a = 1.0;
    FragColor = c;
  } 
  else if (mode == 2) {
    vec4 c = texture(sceneTex, uv);
    float ao = texture(aoTex, uv).r;
    c.rgb *= ao;
    vec3 glow = vec3(0.0);
    for (int level = 1; level <= 6; level++) {
      vec2 o = px * exp2(float(level)) * 0.5;
      float l = float(level);
      glow += 0.25 * (textureLod(bloomTex, uv + o, l).rgb +textureLod(bloomTex, uv - o, l).rgb +textureLod(bloomTex, uv + vec2(o.x, -o.y), l).rgb +textureLod(bloomTex, uv + vec2(-o.x, o.y), l).rgb);
    }
    glow = 1.0 - exp(-glow*glowStrength);
    c.rgb += (1.0 - c.rgb)*glow;
    c.a = max(c.a, max(glow.r, max(glow.g, glow.b)));
    FragColor = c;
  }
}
