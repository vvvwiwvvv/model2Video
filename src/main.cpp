// w includes
#include <SFML/Graphics.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Window/Window.hpp>
#include <SFML/Window/WindowEnums.hpp>
#include <algorithm>
#include <assimp/GltfMaterial.h>
#include <assimp/Importer.hpp>
#include <assimp/color4.h>
#include <assimp/material.h>
#include <assimp/mesh.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <glad/glad.h>
#include <glm/common.hpp>
#include <glm/detail/qualifier.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/ext/vector_int4.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/color_space.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/matrix.hpp>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
// ty learnopengl ogldev assimp stack overflow

// for windows (may or may not work i dont have windows)
#ifdef _WIN32
#define POPEN(cmd, mode) _popen(cmd, mode "b")
#define PCLOSE(pipe) _pclose(pipe)
#else
#define POPEN(cmd, mode) popen(cmd, mode)
#define PCLOSE(pipe) pclose(pipe)
#endif

// function for creating shader program
GLuint createShaderProgram(const std::string &vertexShaderPath, const std::string &fragmentShaderPath) {
  std::stringstream ss{};
  std::string vertexShaderSource{};
  std::string fragmentShaderSource{};
  std::ifstream file{vertexShaderPath};
  // openfiles
  if (file.is_open()) {
    ss << file.rdbuf();
    vertexShaderSource = ss.str();
    file.close();
  }
  ss.str(std::string{});
  file.open(fragmentShaderPath);
  if (file.is_open()) {
    ss << file.rdbuf();
    fragmentShaderSource = ss.str();
    file.close();
  }
  GLuint program = glCreateProgram();
  GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
  GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
  const char *cVertexSource = vertexShaderSource.c_str();
  glShaderSource(vertexShader, 1, &cVertexSource, nullptr);
  glCompileShader(vertexShader);
  const char *cFragmentSource = fragmentShaderSource.c_str();
  glShaderSource(fragmentShader, 1, &cFragmentSource, nullptr);
  glCompileShader(fragmentShader);
  glAttachShader(program, vertexShader);
  glAttachShader(program, fragmentShader);
  glLinkProgram(program);
  glDetachShader(program, vertexShader);
  glDetachShader(program, fragmentShader);
  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);
  return program;
}

// takes shadertoy shader which has a standard format and converts
// then makes programs, same as regular program
GLuint createSkyShaderProgram(const std::string &fragmentShaderPath) {

  // same as program (mostly)
  std::stringstream ss{};
  std::string vertexShaderSource{};
  std::string fragmentShaderSource{};
  std::ifstream file{"assets/shaders/vert.vert"};
  // openfiles
  if (file.is_open()) {
    ss << file.rdbuf();
    vertexShaderSource = ss.str();
    file.close();
  }
  ss.str(std::string{});
  file.open(fragmentShaderPath);
  if (file.is_open()) {
    ss << file.rdbuf();
    fragmentShaderSource = ss.str();
    file.close();
  }

  // convert
  fragmentShaderSource =
      "#version 460 core\n"
      "out vec4 FragColor;\n"
      "uniform vec3  iResolution;\n"
      "uniform float iTime;\n"
      "uniform vec4  iMouse;\n"
      "uniform sampler2D iChannel0, iChannel1, iChannel2, iChannel3;\n" +
      fragmentShaderSource +
      "\nvoid main() {\n"
      "mainImage(FragColor, gl_FragCoord.xy);\n"
      "if (any(isnan(FragColor)) || any(isinf(FragColor))) {\n"
      "FragColor = vec4(0.0, 0.0, 0.0, 1.0);\n"
      "}\n"
      "}\n";

  GLuint program = glCreateProgram();
  GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
  GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
  const char *cVertexSource = vertexShaderSource.c_str();
  glShaderSource(vertexShader, 1, &cVertexSource, nullptr);
  glCompileShader(vertexShader);
  const char *cFragmentSource = fragmentShaderSource.c_str();
  glShaderSource(fragmentShader, 1, &cFragmentSource, nullptr);
  glCompileShader(fragmentShader);
  glAttachShader(program, vertexShader);
  glAttachShader(program, fragmentShader);
  glLinkProgram(program);
  glDetachShader(program, vertexShader);
  glDetachShader(program, fragmentShader);
  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);

  return program;
}

std::vector<glm::vec3> skycols;
float stepTime = 0.05;
int noiseChannels = 4;
// get loop time
float findSkyLoop(GLuint skyProgram, GLuint skyVao, GLuint *noiseTex) {
  // creates a whole new 32x32 buffer, does a whole render loop and tries to
  // find a similar frame

  float minTime = 0.5;
  float maxTime = 60;
  float bestMatch = 999999;
  float bestMatchTime = -1.0;
  int size = 64;
  GLuint fb[2], tex[2];
  glGenFramebuffers(2, fb);
  glGenTextures(2, tex);
  for (int i = 0; i < 2; i++) {
    glBindTexture(GL_TEXTURE_2D, tex[i]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex[i], 0);
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  // quick draw function
  auto renderAt = [&](float t, GLuint fbo) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, size, size);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glUseProgram(skyProgram);
    glBindVertexArray(skyVao);
    for (int i = 0; i < noiseChannels; i++) {
      std::string name = "iChannel" + std::to_string(i);
      glActiveTexture(GL_TEXTURE0 + i);
      glBindTexture(GL_TEXTURE_2D, noiseTex[i]);
      glUniform1i(glGetUniformLocation(skyProgram, name.c_str()), i);
    }
    glActiveTexture(GL_TEXTURE0);
    glUniform3f(glGetUniformLocation(skyProgram, "iResolution"), (float)size, (float)size, 1.0f);
    glUniform1f(glGetUniformLocation(skyProgram, "iTime"), t);
    glUniform4f(glGetUniformLocation(skyProgram, "iMouse"), 0, 0, 0, 0);
    glUniform1f(glGetUniformLocation(skyProgram, "uSkyRot"), 0.0f);
    glUniform1f(glGetUniformLocation(skyProgram, "uSkyScale"), 1.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glDepthMask(GL_TRUE);
  };

  std::vector<unsigned char> startFrame(size * size * 4);
  std::vector<unsigned char> currentFrame(size * size * 4);

  // do render loop and get minimim diff and its time
  for (float t = 0; t <= maxTime; t += stepTime) {

    renderAt(0.0f, fb[0]);
    glBindFramebuffer(GL_FRAMEBUFFER, fb[0]);
    glReadPixels(0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, startFrame.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    renderAt(t, fb[1]);
    glBindFramebuffer(GL_FRAMEBUFFER, fb[1]);
    glReadPixels(0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, currentFrame.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glm::vec3 avg(0.0f);
    for (int i = 0; i < size * size; i++) {
      avg.r += currentFrame[i * 4 + 0];
      avg.g += currentFrame[i * 4 + 1];
      avg.b += currentFrame[i * 4 + 2];
    }
    skycols.push_back(avg / (size * size * 255.0f));

    long diff = 0;
    int n = size * size;
    for (int i = 0; i < n; i++) {
      diff += std::abs((int)startFrame[i * 4 + 0] - (int)currentFrame[i * 4 + 0]);
      diff += std::abs((int)startFrame[i * 4 + 1] - (int)currentFrame[i * 4 + 1]);
      diff += std::abs((int)startFrame[i * 4 + 2] - (int)currentFrame[i * 4 + 2]);
    }
    float average = (float)diff / (n * 3 * 255.0f);

    if ((t < minTime)) {
      continue;
    }
    if (average < bestMatch) {
      bestMatch = average;
      bestMatchTime = t;
    }
    if (average <= 0.01f) {
      std::cout << "Match found" << t << average << std::endl;
      break;
    }
  }
  glDeleteFramebuffers(2, fb);
  glDeleteTextures(2, tex);

  // fallback
  std::cout << "Suitable match not found" << bestMatch << bestMatchTime << std::endl;
  return bestMatchTime;
}

// for post
auto makeTex(GLuint internal, GLuint format, GLuint type, GLint filter, int width, int height) {
  GLuint t;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, internal, width, height, 0, format, type, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return t;
}

auto makeFbo(GLuint color, GLuint depth) {
  GLuint f;
  glGenFramebuffers(1, &f);
  glBindFramebuffer(GL_FRAMEBUFFER, f);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
  if (depth) {
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
  }
  return f;
}

// struct for each vertex for the glb loader
struct Vertex {
  glm::vec3 Position;
  glm::vec3 Normal;
  glm::vec2 TexCoords;
  glm::ivec4 boneID = glm::ivec4(0);
  glm::vec4 boneWeight = glm::vec4(0.0);
  glm::vec4 Colour = glm::vec4(1.0f);
};

// animation bone struct
struct bone {
  int id;
  glm::mat4 offset;
};
std::unordered_map<std::string, bone> boneMap;
int boneNum = 0;
sf::Font font("assets/VCR_OSD_MONO.ttf");

// animation stuff
int bonenumber = 256;
const aiNode *sceneRoot = nullptr;
const aiAnimation *currentAnimation = nullptr;
float animationTime = 0.0f;
std::vector<const aiNode *> nodeMap;
std::vector<glm::mat4> globalNode;
std::vector<glm::mat4> boneMatrix(bonenumber, glm::mat4(1.f));

float animationSpeed = 1;
int animationbounce = 0;
int animationbouncelinear = 0;
// vvv  animation function

glm::mat4 interpolateAnimation(const aiNodeAnim *anim, float t) {
  glm::vec3 T(0.0f), S(1.0f);
  glm::quat R(1.0f, 0.0f, 0.0f, 0.0f);

  // animate pos
  if (anim->mNumPositionKeys > 0) {
    int n = anim->mNumPositionKeys;
    int k = 0;
    while (k < n - 1 && t >= anim->mPositionKeys[k + 1].mTime) {
      k++;
    }
    if (k < n - 1) {
      auto &a = anim->mPositionKeys[k].mValue;
      auto &b = anim->mPositionKeys[k + 1].mValue;
      float span = anim->mPositionKeys[k + 1].mTime - anim->mPositionKeys[k].mTime;
      float f = span > 0 ? std::clamp(float(t - anim->mPositionKeys[k].mTime) / span, 0.0f, 1.0f) : 0.0f;
      T = glm::vec3(a.x, a.y, a.z) * (1.0f - f) + glm::vec3(b.x, b.y, b.z) * f;
    } else {
      auto &p = anim->mPositionKeys[k].mValue;
      T = glm::vec3(p.x, p.y, p.z);
    }
  }

  // animate rotation
  if (anim->mNumRotationKeys > 0) {
    int n = anim->mNumRotationKeys;
    int k = 0;
    while (k < n - 1 && t >= anim->mRotationKeys[k + 1].mTime)
      k++;
    if (k < n - 1) {
      auto &a = anim->mRotationKeys[k].mValue;
      auto &b = anim->mRotationKeys[k + 1].mValue;
      float span = anim->mRotationKeys[k + 1].mTime - anim->mRotationKeys[k].mTime;
      float f = span > 0 ? std::clamp(float(t - anim->mRotationKeys[k].mTime) / span, 0.0f, 1.0f) : 0.0f;
      R = glm::slerp(glm::quat(a.w, a.x, a.y, a.z), glm::quat(b.w, b.x, b.y, b.z), f);
    } else {
      auto &q = anim->mRotationKeys[k].mValue;
      R = glm::quat(q.w, q.x, q.y, q.z);
    }
  }

  // animate scale
  if (anim->mNumScalingKeys > 0) {
    int n = anim->mNumScalingKeys;
    int k = 0;
    while (k < n - 1 && t >= anim->mScalingKeys[k + 1].mTime)
      k++;
    if (k < n - 1) {
      auto &a = anim->mScalingKeys[k].mValue;
      auto &b = anim->mScalingKeys[k + 1].mValue;
      float span = anim->mScalingKeys[k + 1].mTime - anim->mScalingKeys[k].mTime;
      float f = span > 0 ? std::clamp(float(t - anim->mScalingKeys[k].mTime) / span, 0.0f, 1.0f) : 0.0f;
      S = glm::vec3(a.x, a.y, a.z) * (1.0f - f) + glm::vec3(b.x, b.y, b.z) * f;
    } else {
      auto &s = anim->mScalingKeys[k].mValue;
      S = glm::vec3(s.x, s.y, s.z);
    }
  }

  // return matrix with all transforms
  return glm::translate(glm::mat4(1.0f), T) * glm::mat4_cast(R) * glm::scale(glm::mat4(1.0f), S);
}

// rescurse though hierarchy
void recurse(const aiNode *node, const glm::mat4 &parent, int id) {

  glm::mat4 local = glm::transpose(glm::make_mat4(&node->mTransformation.a1));
  if (currentAnimation) {
    for (int i = 0; i < currentAnimation->mNumChannels; i++) {
      const aiNodeAnim *channel = currentAnimation->mChannels[i];
      if (std::string(channel->mNodeName.C_Str()) == node->mName.C_Str()) {
        // if animation uses the node
        local = interpolateAnimation(channel, animationTime);
        break;
      }
    }
  }
  // parent and current transforms
  glm::mat4 global = parent * local;
  if (id >= 0 && id < (int)globalNode.size()) {
    globalNode[id] = global;
  }
  auto i = boneMap.find(node->mName.C_Str());
  if (i != boneMap.end() && i->second.id < bonenumber && i->second.id < (int)boneMatrix.size()) {
    boneMatrix[i->second.id] = global * i->second.offset;
  }
  // recurse into children and do the same
  for (int c = 0; c < node->mNumChildren; c++) {
    int childId = -1;
    for (int j = 0; j < (int)nodeMap.size(); j++) {
      if (nodeMap[j] == node->mChildren[c]) {
        childId = j;
        break;
      }
    }
    recurse(node->mChildren[c], global, childId);
  }
}

void updateAnimation(float time) {
  if (!currentAnimation) {
    return;
  }
  float mult = time * animationSpeed - std::floor(time * animationSpeed);
  if (animationbounce) {
    mult = animationbouncelinear ? 1.0f - std::abs(2.0f * mult - 1.0f) : 0.5f * (1.0f - std::cos(2.0f * glm::pi<float>() * mult));
  }
  animationTime = mult * static_cast<float>(currentAnimation->mDuration);
  // reset and recurse
  for (auto &m : boneMatrix) {
    m = glm::mat4(1.0f);
  }
  for (auto &m : globalNode) {
    m = glm::mat4(1.0f);
  }
  recurse(sceneRoot, glm::mat4(1.0f), 0);
}

// the gui took forever
// struct for the gui buttons
struct option {
  int btnNo;                                                        // no of buttons
  sf::Text prompt = sf::Text(font);                                 // text
  char type;                                                        // type (for bool check etc)
  float *fptr[3] = {nullptr, nullptr, nullptr};                     // float pointer nullptr so can check if ptrs
  int *iptr = nullptr;                                              // int pointer
  sf::Text t[3] = {sf::Text(font), sf::Text(font), sf::Text(font)}; // texts
  sf::RectangleShape shape;                                         // box itself
  sf::RectangleShape c[3];                                          // field box
};

// stores buttons
std::vector<option> options;

// various button types "contructors"
void btnBool(std::string prompt, int *ptr) {
  option o;
  o.btnNo = 0;
  o.type = 'b';
  o.iptr = ptr;
  o.prompt.setString(prompt);
  options.push_back(o);
};

void btnFloat(std::string prompt, float *ptr) {
  option o;
  o.btnNo = 1;
  o.type = 'f';
  o.fptr[0] = ptr;
  o.prompt.setString(prompt);
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g", *ptr);
  o.t[0].setString(buf);
  options.push_back(o);
}
void btnInt(std::string prompt, int *ptr) {
  option o;
  o.btnNo = 1;
  o.type = 'i';
  o.iptr = ptr;
  o.prompt.setString(prompt);
  o.t[0].setString(std::to_string(*ptr));
  options.push_back(o);
}
void btnVec(std::string prompt, glm::vec3 *vec) {
  option o;
  o.btnNo = 3;
  o.type = 'v';
  o.fptr[0] = &vec->x;
  o.fptr[1] = &vec->y;
  o.fptr[2] = &vec->z;
  o.prompt.setString(prompt);
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g", *o.fptr[0]);
  o.t[0].setString(buf);
  std::snprintf(buf, sizeof(buf), "%g", *o.fptr[1]);
  o.t[1].setString(buf);
  std::snprintf(buf, sizeof(buf), "%g", *o.fptr[2]);
  o.t[2].setString(buf);
  options.push_back(o);
}
void startBtn() {
  option o;
  o.btnNo = 0;
  o.type = 's';
  o.prompt.setString("START RENDER");
  options.push_back(o);
}

// TO DO :
//   main
int main() {
  // vars
  bool running = true;
  float border = 3.f;
  float skyLoopTime;
  std::string name = "okuu.glb";

  std::vector<std::string> glbs;
  std::vector<sf::RectangleShape> glbrects;
  std::vector<sf::Text> glbtext;

  sf::Color col(200, 200, 200, 255);
  sf::Color coldark(50, 50, 50, 255);
  sf::Color colhover(100, 100, 100, 255);
  sf::RenderWindow windowpre(sf::VideoMode({800, 800}), "Setup", sf::Style::Titlebar | sf::Style::Close);

  Assimp::Importer importer;

  windowpre.clear(sf::Color::Black);
  windowpre.display();
  windowpre.setMaximumSize(sf::Vector2u{800, 800});
  windowpre.setMinimumSize(sf::Vector2u{800, 800});
  // get all files in directory and display
  std::vector<std::string> glbnames;
  for (const auto &entry : std::filesystem::directory_iterator(
           std::string(std::filesystem::current_path()) +
           std::string("/assets/in/"))) {
    if (!importer.IsExtensionSupported(entry.path().extension().string())) {
      continue;
    }
    glbnames.push_back(entry.path().filename().string());
  }

  std::sort(glbnames.begin(), glbnames.end());
  for (const auto &n : glbnames) {
    glbs.push_back(n);
    glbrects.push_back(sf::RectangleShape({600, 0}));
    glbtext.push_back(sf::Text(font, n, 0));
  }

  float rat = (800 / static_cast<float>(glbs.size()));

  std::vector<bool> glbHasAnim(glbs.size(), false);
  Assimp::Importer probe;
  for (int i = 0; i < glbs.size(); i++) {
    const aiScene *s = probe.ReadFile("assets/in/" + glbs[i], aiProcess_Triangulate);
    glbHasAnim[i] = s && s->mNumAnimations > 0;
    probe.FreeScene();
  }
  // init glb renderables
  for (int i = 0; i < glbs.size(); i++) {
    sf::Vector2f pos = {border, border + i * rat};
    glbrects[i].setPosition(pos);
    glbtext[i].setPosition({pos.x, pos.y - border * 2});

    glbrects[i].setFillColor(sf::Color::Black);
    glbtext[i].setFillColor(sf::Color::White);
    glbtext[i].setCharacterSize(std::min(rat, 100.f));
    glbrects[i].setSize({800.f - border * 2, rat - border * 2});

    glbrects[i].setOutlineColor(col);
    glbrects[i].setOutlineThickness(border);
  }

  // vars (bools are ints due to older implementation)
  auto camAxis = glm::vec3(0.0, 0.0, 0.0);
  float camSpeed = 1.0f;
  auto axis = glm::vec3(0.5f, 0.7f, 0.3f);
  auto axisOffset = glm::vec3(1.f, 0.f, 0.f);
  float axisAngle = 0.f;
  float speed = 1.0f;
  auto location = glm::vec3(0.0f, 0.0f, 3.0f);
  auto fov = 45.0f;
  auto lightdir = glm::vec3(0.5, 1.0, 0.8);
  auto basecol = glm::vec3(0.2, 0.2, 0.9);
  auto bgCol = glm::vec3(0.0f, 0.0f, 0.0f);
  auto lightcol = glm::vec3(0.0, 0.0, 0.0);
  int width = 800;
  int height = 800;
  auto displacement = glm::vec3(0.0f, 0.0f, 0.0f);
  float maxDisplacement = 30.0;
  float minDisplacement = 0.6;
  int trans = 0;
  int render = 1;
  int shadow = 1;
  int texEnable = 1;
  int skylight = 1;
  float lighten = 0.0;
  float contrast = 1.0;
  float skyLoopSpeed = 1.0;
  int skybounce = 0;
  int skybouncelinear = 0;
  int animate = 0;
  int animId = 0;
  int pointCloud = 0;
  float pointSize = 2.0f;
  float loopTime = 5;
  float aoStrength = 1.0f;
  float aoRadius = 0.08f;
  float glowStrength = 1.0f;
  float glowThreshold = 1.0f;

  // add all buttons
  btnFloat("Loop time", &loopTime);
  btnFloat("Camera Rotation Speed", &camSpeed);
  btnVec("Camera Rotation axis", &camAxis);
  btnFloat("Model Rotation Speed", &speed);
  btnVec("Model Rotation Axis Offset", &axisOffset);
  btnFloat("Model Inital Rotation Angle Offset", &axisAngle);
  btnVec("Rotation Axis", &axis);
  btnFloat("FOV", &fov);
  btnVec("View Displacement", &location);
  btnVec("Displacement per Frame", &displacement);
  btnFloat("Max Displacement", &maxDisplacement);
  btnFloat("Minimum Displacement", &minDisplacement);
  btnBool("Enable Model Texture", &texEnable);
  btnBool("Enable Model Animations", &animate);
  btnFloat("Model Animation Speed", &animationSpeed);
  btnBool("Model Animation Bounce", &animationbounce);
  btnBool("Model Bounce Linear", &animationbouncelinear);
  btnBool("Enable Point Cloud", &pointCloud);
  btnFloat("Point Size", &pointSize);
  btnVec("Fallback Model Colour", &basecol);
  btnBool("Opaque Background in Gif", &trans);
  btnVec("Background Colour", &bgCol);
  btnBool("Sky Shader bounce", &skybounce);
  btnBool("Sky Shader Linear Bounce", &skybouncelinear);
  btnFloat("Sky Shader Speed", &skyLoopSpeed);
  btnVec("Light Offset", &lightdir);
  btnVec("Light Colour", &lightcol);
  btnBool("Use Sky Shader Light", &skylight);
  btnBool("Enable Shadows", &shadow);
  btnFloat("Lighten Amount", &lighten);
  btnFloat("Contrast Amount", &contrast);
  btnInt("Window Width", &width);
  btnInt("Window Height", &height);
  btnFloat("Ambient Occlusion Strength", &aoStrength);
  btnFloat("Ambient Occlusion Radius", &aoRadius);
  btnFloat("Glow Strength", &glowStrength);
  btnFloat("Glow Threshold", &glowThreshold);
  btnBool("Output gif", &render);

  startBtn();

  // ratio
  rat = 800.f / options.size();

  // init option renderables
  for (int i = 0; i < options.size(); i++) {
    sf::Vector2f pos = {border, border + i * rat};
    options[i].shape.setPosition(pos);
    options[i].shape.setSize({800 - border * 2, rat - border * 2});
    options[i].shape.setOutlineThickness(border);
    options[i].shape.setOutlineColor(col);
    options[i].shape.setFillColor(sf::Color::Black);
    options[i].prompt.setCharacterSize(std::min(rat, 100.f));
    options[i].prompt.setFillColor(sf::Color::White);
    options[i].prompt.setPosition({pos.x, pos.y - border * 2});

    for (int j = 0; j < options[i].btnNo; j++) {
      float x = 800.f - (options[i].btnNo - j) * (100 - 1);
      options[i].c[j].setPosition({x, pos.y});
      options[i].c[j].setSize({80.f, rat - (6 * 1.5f)});

      options[i].c[j].setFillColor(sf::Color(100, 100, 100));
      options[i].c[j].setOutlineThickness(1);

      options[i].t[j].setCharacterSize(13.f);
      options[i].t[j].setFillColor(sf::Color::White);
      options[i].t[j].setPosition({x + 10.f, -1 + pos.y + (rat - std::min(rat, 100.f)) * 0.4f});
    }
  }

  // model choosing gameloop
  while (running) {
    windowpre.clear(sf::Color::Black);
    while (const std::optional event = windowpre.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        return 0;
      }
      if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
        // math instead of bounding so clampable
        float pos = static_cast<float>(sf::Mouse::getPosition(windowpre).y);
        int option = std::clamp(static_cast<int>(pos / 800 * glbs.size()), 0, static_cast<int>(glbs.size() - 1));
        std::cout << option << std::endl;
        std::cout << glbs[option] << std::endl;
        name = glbs[option];
        running = false;
      }
    }
    // render buttons
    for (int rect = 0; rect < glbrects.size(); rect++) {
      if (std::clamp(static_cast<int>(static_cast<float>(sf::Mouse::getPosition(windowpre).y) / 800 * glbs.size()), 0, static_cast<int>(glbs.size() - 1)) == rect) {
        if (glbHasAnim[rect]) {
          glbrects[rect].setFillColor(sf::Color(146, 191, 145, 255));
          glbrects[rect].setOutlineColor(sf::Color(68, 91, 66, 255));
        } else {
          glbrects[rect].setFillColor(coldark);
          glbtext[rect].setFillColor(colhover);
        }
      } else {
        if (glbHasAnim[rect]) {
          glbrects[rect].setFillColor(sf::Color(161, 222, 182, 255));
          glbrects[rect].setOutlineColor(sf::Color(146, 191, 145, 255));
        } else {
          glbrects[rect].setFillColor(sf::Color::Black);
          glbtext[rect].setFillColor(col);
        }
      }
      windowpre.draw(glbrects[rect]);
    }
    for (auto text : glbtext) {
      windowpre.draw(text);
    }
    windowpre.display();
  }

  running = true;

  std::string skyname = "NONE";
  std::vector<sf::RectangleShape> skyrects;
  std::vector<sf::Text> skytext;
  std::vector<std::string> skies;

  // get all files in directory and display

  std::vector<std::string> skynames;
  for (const auto &entry : std::filesystem::directory_iterator(std::string(std::filesystem::current_path()) + std::string("/assets/shaders/"))) {
    if (entry.path().filename().extension().string() != ".frag") {
      continue;
    }
    skynames.push_back(entry.path().filename().string());
  }
  std::sort(skynames.begin(), skynames.end());
  for (const auto &n : skynames) {
    skies.push_back(n);
    skyrects.push_back(sf::RectangleShape({600, 0}));
    skytext.push_back(sf::Text(font, n, 0));
  }

  skies.push_back("NONE");
  skyrects.push_back(sf::RectangleShape({600, 0}));
  skytext.push_back(sf::Text(font, "NONE", 0));
  rat = 800.f / skies.size();

  // init sky renderables
  for (int i = 0; i < skies.size(); i++) {
    sf::Vector2f pos = {border, border + i * rat};
    skyrects[i].setPosition(pos);
    skytext[i].setPosition({pos.x, pos.y - border * 2});

    skyrects[i].setFillColor(sf::Color::Black);
    skytext[i].setFillColor(sf::Color::White);

    skytext[i].setCharacterSize(std::min(rat, 50.f));
    skyrects[i].setSize({800.f - border * 2, rat - border * 2});

    skyrects[i].setOutlineColor(col);
    skyrects[i].setOutlineThickness(border);
  }

  // ratio

  // sky shader selection gameloop
  while (running) {
    windowpre.clear(sf::Color::Black);
    while (const std::optional event = windowpre.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        return 0;
      }
      if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
        // math instead of bounding so clampable
        float pos = static_cast<float>(sf::Mouse::getPosition(windowpre).y);
        int option = std::clamp(static_cast<int>(pos / 800 * skies.size()), 0, static_cast<int>(skies.size() - 1));
        std::cout << option << std::endl;
        std::cout << skies[option] << std::endl;
        skyname = skies[option];
        running = false;
      }
    }
    // render buttons
    for (int rect = 0; rect < skyrects.size(); rect++) {
      if (std::clamp(static_cast<int>(static_cast<float>(sf::Mouse::getPosition(windowpre).y) / 800 * skies.size()), 0, static_cast<int>(skies.size() - 1)) == rect) {
        skyrects[rect].setFillColor(colhover);
        skyrects[rect].setOutlineColor(coldark);
      } else {
        skyrects[rect].setFillColor(sf::Color::Black);
        skyrects[rect].setOutlineColor(col);
      }
      windowpre.draw(skyrects[rect]);
    }
    for (auto text : skytext) {
      windowpre.draw(text);
    }
    windowpre.display();
  }
  running = true;

  // set to -1 for unset
  int selectedBox = 1;
  int selectedOption = 1;

  // options gameloop
  while (running) {
    // use map cause it converts to float automatically and is safer i think
    sf::Vector2f mousePos = windowpre.mapPixelToCoords(sf::Mouse::getPosition(windowpre));
    windowpre.clear(sf::Color::Black);

    while (const std::optional event = windowpre.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        return 0;
      }
      // select button / flip boolean button / start render / type into selected
      if (const auto *mouseBtn = event->getIf<sf::Event::MouseButtonPressed>()) {
        if (mouseBtn->button == sf::Mouse::Button::Left) {
          sf::Vector2f mpos = windowpre.mapPixelToCoords(sf::Mouse::getPosition(windowpre));
          selectedBox = -1;
          selectedOption = -1;
          for (int i = 0; i < options.size(); i++) {
            if (options[i].shape.getGlobalBounds().contains(mousePos)) {
              if (options[i].type == 'b') { // boolean button
                *options[i].iptr = !(*options[i].iptr);
              } else if (options[i].type == 's') { // startbutton
                running = false;
                // set all options to label, so no need to manually enter
                // dont set them straight away cause a mistype may crash
                for (int op = 0; op < options.size(); op++) {
                  if (options[op].type == 'i') {
                    *options[op].iptr = std::stoi(options[op].t[0].getString().toAnsiString());
                  } else if (*options[op].fptr != nullptr) {
                    for (int bo = 0; bo < options[op].btnNo; bo++) {
                      *options[op].fptr[bo] = std::stof(options[op].t[bo].getString().toAnsiString());
                    }
                  }
                }
              }
            }
            for (int j = 0; j < options[i].btnNo; j++) {
              if (options[i].c[j].getGlobalBounds().contains(mpos)) {
                selectedOption = i;
                selectedBox = j;
              }
            }
          }
        }
      }
      if (selectedOption != -1 && selectedBox != -1) {
        if (const auto *textEvent = event->getIf<sf::Event::TextEntered>()) {
          auto character = textEvent->unicode;
          std::string value = options[selectedOption].t[selectedBox].getString().toAnsiString(); // holy nest something abt deprecated

          // backspace -> pop back
          if (character == 8) {
            if (!value.empty()) {
              value.pop_back();
              options[selectedOption].t[selectedBox].setString(value);
            }
            // enter -> convert and apply
          } else if (character == 13) {
            if (options[selectedOption].type == 'i') {

              *options[selectedOption].iptr = std::stoi(value);
              options[selectedOption].t[selectedBox].setString(value);

            } else if (options[selectedOption].fptr[selectedBox] != nullptr) {

              *options[selectedOption].fptr[selectedBox] = stof(value);
              options[selectedOption].t[selectedBox].setString(value);
            }
            selectedBox = -1;
            selectedOption = -1;
            // enter text
          } else if ((character >= '0' && character <= '9') || character == '.' || character == '-') {
            value = value + static_cast<char>(character);
            options[selectedOption].t[selectedBox].setString(value);
          }
        }
      }
    }

    // hover colours
    for (int i = 0; i < options.size(); i++) {
      if (options[i].type == 'b') {
        if (*options[i].iptr == 1) {
          if (options[i].shape.getGlobalBounds().contains(mousePos)) {

            options[i].shape.setFillColor(sf::Color(146, 191, 145, 255));
            options[i].shape.setOutlineColor(sf::Color(68, 91, 66, 255));

          } else {

            options[i].shape.setFillColor(sf::Color(161, 222, 182, 255));
            options[i].shape.setOutlineColor(sf::Color(146, 191, 145, 255));
          }
        } else {
          if (options[i].shape.getGlobalBounds().contains(mousePos)) {

            options[i].shape.setFillColor(sf::Color(194, 136, 133, 255));
            options[i].shape.setOutlineColor(sf::Color(117, 58, 58, 255));

          } else {
            options[i].shape.setFillColor(sf::Color(250, 191, 187, 255));
            options[i].shape.setOutlineColor(sf::Color(194, 136, 133, 255));
          }
        }
      } else {
        if (options[i].shape.getGlobalBounds().contains(mousePos)) {
          options[i].shape.setFillColor(colhover);
          options[i].shape.setOutlineColor(coldark);
        } else {
          options[i].shape.setFillColor(sf::Color::Black);
          options[i].shape.setOutlineColor(col);
        }
      }

      windowpre.draw(options[i].shape);
      windowpre.draw(options[i].prompt);

      // render buttons
      for (int j = 0; j < options[i].btnNo; j++) {
        if (j == selectedBox && i == selectedOption) {
          options[i].c[j].setOutlineColor(coldark);
          options[i].c[j].setFillColor(colhover);
        } else {

          options[i].c[j].setOutlineColor(col);
          options[i].c[j].setFillColor(sf::Color::Black);
        }
        // render rest
        windowpre.draw(options[i].c[j]);
        windowpre.draw(options[i].t[j]);
      }
    }
    windowpre.display();
  }

  running = true;

  // 3d model loader w assimp
  const aiScene *object = importer.ReadFile("assets/in/" + name, aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_LimitBoneWeights);

  if (animate) {
    std::vector<std::string> anims;
    std::vector<sf::RectangleShape> animrects;
    std::vector<sf::Text> animtext;

    // get all animations
    for (int i = 0; i < object->mNumAnimations; i++) {
      anims.push_back(object->mAnimations[i]->mName.C_Str());
      animrects.push_back(sf::RectangleShape({600, 0}));
      animtext.push_back(sf::Text(font, std::to_string(i) + std::string(": ") + std::string(object->mAnimations[i]->mName.C_Str()), 0));
    }
    float rat = (800 / static_cast<float>(anims.size()));

    if (anims.size() < 1) {
      running = false;
      animate = false;
      std::cout << "NO ANIMATIONS FOUND" << std::endl;
    }
    // init animation renderables
    for (int i = 0; i < anims.size(); i++) {
      sf::Vector2f pos = {border, border + i * rat};
      animrects[i].setPosition(pos);
      animtext[i].setPosition({pos.x, pos.y - border * 2});

      animrects[i].setFillColor(sf::Color::Black);
      animtext[i].setFillColor(sf::Color::White);

      animtext[i].setCharacterSize(std::min(rat, 100.f));
      animrects[i].setSize({800.f - border * 2, rat - border * 2});

      animrects[i].setOutlineColor(col);
      animrects[i].setOutlineThickness(border);
    }

    while (running) {
      windowpre.clear(sf::Color::Black);
      while (const std::optional event = windowpre.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
          return 0;
        }
        if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
          // math instead of bounding so clampable
          float pos = static_cast<float>(sf::Mouse::getPosition(windowpre).y);
          int option = std::clamp(static_cast<int>(pos / 800 * anims.size()), 0, static_cast<int>(anims.size() - 1));
          std::cout << option << std::endl;
          std::cout << anims[option] << std::endl;
          animId = option;
          running = false;
        }
      }

      // render buttons
      for (int rect = 0; rect < animrects.size(); rect++) {
        if (std::clamp(static_cast<int>(static_cast<float>(sf::Mouse::getPosition(windowpre).y) / 800 * anims.size()), 0, static_cast<int>(anims.size() - 1)) == rect) {
          animrects[rect].setFillColor(colhover);
          animrects[rect].setOutlineColor(coldark);
        } else {
          animrects[rect].setFillColor(sf::Color::Black);
          animrects[rect].setOutlineColor(col);
        }
        windowpre.draw(animrects[rect]);
      }
      for (auto text : animtext) {
        windowpre.draw(text);
      }
      windowpre.display();
    }
  }

  windowpre.close();
  running = true;
  // window setup
  sf::ContextSettings settings{.depthBits = 24, .stencilBits = 8, .antiAliasingLevel = 4, .majorVersion = 4, .minorVersion = 6, .attributeFlags = sf::ContextSettings::Core};
  sf::Window window(sf::VideoMode({static_cast<uint32_t>(width), static_cast<uint32_t>(height)}), "3D renderer", sf::Style::Default, sf::State::Windowed, settings);

  window.setMaximumSize(sf::Vector2u{static_cast<uint>(width), static_cast<uint>(height)});
  window.setMinimumSize(sf::Vector2u{static_cast<uint>(width), static_cast<uint>(height)});
  window.setVerticalSyncEnabled(true);
  auto size = window.getSize();
  float aspect = static_cast<float>(size.x) / static_cast<float>(size.y);

  // opengl setup
  if (!gladLoadGL()) {
    std::cerr << "Failed to initialize GL\n";
    return -1;
  }

  GLuint sceneTex = makeTex(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR, width, height);
  GLuint depthTex = makeTex(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, GL_NEAREST, width, height);
  GLuint aoTex = makeTex(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR, width, height);
  GLuint sceneFbo = makeFbo(sceneTex, depthTex);
  GLuint aoFbo = makeFbo(aoTex, 0);
  GLuint aoBlurTex = makeTex(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR, width, height);
  GLuint aoBlurFbo = makeFbo(aoBlurTex, 0);
  GLuint bloomTex = makeTex(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR, width, height);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  GLuint bloomFbo = makeFbo(bloomTex, 0);
  GLuint msFbo, msBuf[2];
  glGenFramebuffers(1, &msFbo);
  glGenRenderbuffers(2, msBuf);
  glBindFramebuffer(GL_FRAMEBUFFER, msFbo);
  glBindRenderbuffer(GL_RENDERBUFFER, msBuf[0]);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA8, width, height);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msBuf[0]);
  glBindRenderbuffer(GL_RENDERBUFFER, msBuf[1]);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT24, width, height);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msBuf[1]);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    std::cerr << "FBO failed" << std::endl;
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  GLuint postProgram = createShaderProgram("assets/post.vert", "assets/post.frag");

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  GLuint program = createShaderProgram("assets/vertex.glsl", "assets/fragment.glsl");
  if (program == 0) {
    std::cerr << "Shaders not found\n";
    return -1;
  }

  GLuint skyProgram = 0;
  if (skyname != "NONE") {
    skyProgram = createSkyShaderProgram("assets/shaders/" + skyname);

    if (skyProgram == 0) {
      std::cerr << "SkyShaders not found\n";
      return -1;
    }
  }

  // so all meshes keep relative transform
  std::vector<glm::mat4> meshTransforms(object->mNumMeshes, glm::mat4(1.0f)); // placehold
  std::vector<int> nodeMesh(object->mNumMeshes, 0);

  std::vector<const aiNode *> nodes = {object->mRootNode};
  std::vector<glm::mat4> transforms = {glm::transpose(glm::make_mat4(&object->mRootNode->mTransformation.a1))};

  // loop over nodes
  for (int i = 0; i < nodes.size(); i++) {
    const aiNode *node = nodes[i];
    const glm::mat4 world = transforms[i];

    // meshes in node
    for (int m = 0; m < node->mNumMeshes; m++) {

      meshTransforms[node->mMeshes[m]] = world;
      nodeMesh[node->mMeshes[m]] = i;
    }

    for (int child = 0; child < node->mNumChildren; child++) {
      const aiNode *c = node->mChildren[child];
      nodes.push_back(c);
      transforms.push_back(world * glm::transpose(glm::make_mat4(&c->mTransformation.a1)));
    }
  }

  std::vector<Vertex> vertices;
  std::vector<unsigned int> index;

  // for multiple textures
  std::vector<int> meshIndex;
  std::vector<unsigned> meshTexture;
  std::vector<bool> meshSkin;

  // bones
  std::vector<int> meshNode;

  // min and max sizes for scaling down
  glm::vec3 bmin(FLT_MAX);
  glm::vec3 bmax(-FLT_MAX);

  // materials and whether they are transparent (render transparent after so
  // they dont block models behind due to depth)
  std::vector<GLuint> materialTextures(object->mNumMaterials, 0);
  std::vector<bool> materialTexturesTrans(object->mNumMaterials, false);

  std::vector<bool> materialUnlit(object->mNumMaterials, false);
  std::vector<bool> material2Sided(object->mNumMaterials, true);
  std::vector<glm::vec3> materialEmissive(object->mNumMaterials, glm::vec3(0.0f));

  // loop over materials
  for (unsigned mi = 0; mi < object->mNumMaterials; mi++) {
    aiMaterial *mat = object->mMaterials[mi];
    aiString texPath;
    sf::Image img; // use sfml image to add texture
    bool valid = false;
    aiColor4D color = aiColor4D(1, 1, 1, 1);

    int twoSided = 1;
    mat->Get(AI_MATKEY_TWOSIDED, twoSided);
    material2Sided[mi] = (twoSided != 0);

    aiColor4D base(1, 1, 1, 1);
    if (mat->Get(AI_MATKEY_BASE_COLOR, base) != AI_SUCCESS) {
      mat->Get(AI_MATKEY_COLOR_DIFFUSE, base);
    }

    aiColor3D emis(0, 0, 0);
    mat->Get(AI_MATKEY_COLOR_EMISSIVE, emis);

    bool black = base.r < 0.001f && base.g < 0.001f && base.b < 0.001f;
    bool useEmis = (black && (mat->GetTextureCount(aiTextureType_EMISSIVE) > 0 || emis.r > 0 || emis.g > 0 || emis.b > 0));
    int shading = 0;
    mat->Get(AI_MATKEY_SHADING_MODEL, shading);
    materialUnlit[mi] = useEmis || shading == aiShadingMode_Unlit;

    if (!useEmis && mat->GetTextureCount(aiTextureType_EMISSIVE) == 0) {
      float strength = 1.0f;
      mat->Get(AI_MATKEY_EMISSIVE_INTENSITY, strength);
      materialEmissive[mi] = glm::vec3(emis.r, emis.g, emis.b) * strength;
    }

    // if base color or diffuse texture
    if (useEmis ? mat->GetTexture(aiTextureType_EMISSIVE, 0, &texPath) == AI_SUCCESS : (mat->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS || mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS)) {
      std::string texturePath = texPath.C_Str();

      if (!texturePath.empty() && texturePath[0] == '*') {
        // start afer *
        auto *t = object->mTextures[std::stoi(texturePath.substr(1))];
        valid = img.loadFromMemory(t->pcData, t->mWidth);
        std::cout << "SUCCESS" << std::endl;
      } else {
        std::cout << "TEXTURE NOT FOUND, TRYING FILE" << "assets/in/" + texturePath << std::endl;
        valid = img.loadFromFile("assets/in/" + texturePath); // probably wont work
      }
    } else if (useEmis) {
      glm::vec3 c = glm::convertLinearToSRGB(glm::clamp(glm::vec3(emis.r, emis.g, emis.b), 0.0f, 1.0f));
      img.resize({1, 1}, sf::Color(static_cast<uint8_t>(c.r * 255.0f), static_cast<uint8_t>(c.g * 255.0f), static_cast<uint8_t>(c.b * 255.0f)));
      valid = true;
    } else {
      // falback
      if (mat->Get(AI_MATKEY_BASE_COLOR, color) != AI_SUCCESS) {
        mat->Get(AI_MATKEY_COLOR_DIFFUSE, color);
      }
      // getopacity
      float opacity = 1.0f;
      if (mat->Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS) {
        color.a *= opacity;
      }
      // apply by making the image just a 1x1 pixel of colour
      aiString mode;
      bool fall = mat->Get(AI_MATKEY_GLTF_ALPHAMODE, mode) == AI_SUCCESS;
      if (fall || color.r > 0.01f || color.g > 0.01f || color.b > 0.01f) {
        img.resize({1, 1}, sf::Color(static_cast<uint8_t>(color.r * 255.0f), static_cast<uint8_t>(color.g * 255.0f), static_cast<uint8_t>(color.b * 255.0f), static_cast<uint8_t>(color.a * 255.0f)));
        valid = true;
      }
    }

    if (valid) { // see if atleast one method works

      aiString alphaMode;
      if (mat->Get(AI_MATKEY_GLTF_ALPHAMODE, alphaMode) == AI_SUCCESS && std::string(alphaMode.C_Str()) == "OPAQUE") {
        for (unsigned y = 0; y < img.getSize().y; y++) {
          for (unsigned x = 0; x < img.getSize().x; x++) {
            sf::Color c = img.getPixel({x, y});
            c.a = 255;
            img.setPixel({x, y}, c);
          }
        }
      }
      auto p = img.getPixelsPtr();
      int j = 0;
      for (int i = 0; i < (img.getSize().x * img.getSize().y); i++) {
        // get alpha of pixel and see if below 255
        if (p[i * 4 + 3] > 10 && p[i * 4 + 3] < 245) {
          materialTexturesTrans[mi] = true;
          j++;
        }
      }
      materialTexturesTrans[mi] = j > (img.getSize().x * img.getSize().y) / 100;

      img.flipVertically(); // otherwise it becomes evil
      GLuint tex;
      glGenTextures(1, &tex);
      glBindTexture(GL_TEXTURE_2D, tex);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.getSize().x, img.getSize().y, 0, GL_RGBA, GL_UNSIGNED_BYTE, img.getPixelsPtr());
      glGenerateMipmap(GL_TEXTURE_2D);
      materialTextures[mi] = tex;
    }
  }

  std::vector<bool> meshTextureTrans;
  std::vector<bool> meshUnlit;
  std::vector<bool> mesh2Sided;
  std::vector<bool> meshPoints; // for pointcloud
  std::vector<glm::vec3> meshEmissive;

  // loop over meshes
  for (int m = 0; m < object->mNumMeshes; m++) {
    meshIndex.push_back((int)index.size());
    const aiMesh *mesh = object->mMeshes[m];
    int base = static_cast<unsigned int>(vertices.size());

    meshEmissive.push_back(materialEmissive[mesh->mMaterialIndex]);
    meshPoints.push_back(mesh->mPrimitiveTypes == aiPrimitiveType_POINT);
    // bones
    meshNode.push_back(m);

    for (int b = 0; b < mesh->mNumBones; b++) {

      const aiBone *bone = mesh->mBones[b];
      std::string name = bone->mName.C_Str();
      bool used = false;
      for (int i = 0; i < bone->mNumWeights; i++) {
        used = used | (bone->mWeights[i].mWeight > 0.0f);
      }
      if (!used) {
        continue;
      }

      if (boneMap.find(name) == boneMap.end()) {
        boneMap[name] = {boneNum++, glm::transpose(glm::make_mat4(&bone->mOffsetMatrix.a1))};
      }
    }
    // use transforms for relative positions
    glm::mat4 xform = meshTransforms[m];
    glm::mat3 nrmMat = glm::inverseTranspose(glm::mat3(xform));

    // loop over vertices
    for (int i = 0; i < mesh->mNumVertices; i++) {
      Vertex vert;
      // apply transformations like position scale texture coordinates etc
      glm::vec3 pos = {mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z};
      vert.Position = pos;
      glm::vec3 posg = glm::vec3(xform * glm::vec4(pos, 1.0f));
      bmin = glm::min(bmin, posg);
      bmax = glm::max(bmax, posg);
      vert.Normal = mesh->mNormals ? glm::normalize(nrmMat * glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z)) : glm::vec3(0.0f, 1.0f, 0.0f);
      vert.TexCoords = mesh->mTextureCoords[0] ? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y) : glm::vec2(0.0f);
      // add to vertices list
      if (mesh->HasVertexColors(0)) {
        const aiColor4D &c = mesh->mColors[0][i];
        vert.Colour = glm::vec4(glm::convertLinearToSRGB(glm::vec3(c.r, c.g, c.b)), c.a);
      }
      vertices.push_back(vert);
    }

    // weights
    if (mesh->mNumBones > 0) {
      for (int b = 0; b < mesh->mNumBones; b++) {

        const aiBone *bone = mesh->mBones[b];
        auto found = boneMap.find(bone->mName.C_Str());
        if (found == boneMap.end()) {
          continue;
        }
        int id = found->second.id;
        for (int w = 0; w < bone->mNumWeights; w++) {
          int vid = bone->mWeights[w].mVertexId;
          float weight = bone->mWeights[w].mWeight;
          Vertex &v = vertices[base + vid];
          if (v.boneWeight.x == 0.0f) {
            v.boneID.x = id;
            v.boneWeight.x = weight;
          } else if (v.boneWeight.y == 0.0f) {
            v.boneID.y = id;
            v.boneWeight.y = weight;
          } else if (v.boneWeight.z == 0.0f) {
            v.boneID.z = id;
            v.boneWeight.z = weight;
          } else if (v.boneWeight.w == 0.0f) {
            v.boneID.w = id;
            v.boneWeight.w = weight;
          }
        }
      }
    }

    for (int i = 0; i < mesh->mNumFaces; i++) { // adds all indices to index
      aiFace face = mesh->mFaces[i];
      for (int j = 0; j < face.mNumIndices; j++) {
        index.push_back(base + face.mIndices[j]);
      }
    }

    meshTexture.push_back(materialTextures[mesh->mMaterialIndex]);
    // new array incase uses same texture for multiple mesh
    meshTextureTrans.push_back(materialTexturesTrans[mesh->mMaterialIndex]);
    meshSkin.push_back(mesh->mNumBones > 0);
    meshUnlit.push_back(materialUnlit[mesh->mMaterialIndex]);
    mesh2Sided.push_back(material2Sided[mesh->mMaterialIndex]);
  }
  // match the size
  globalNode.assign(nodes.size(), glm::mat4(1.0f));
  nodeMap = nodes;
  sceneRoot = object->mRootNode;

  if ((object->mNumAnimations > 0 && animId < (int)object->mNumAnimations)) {
    currentAnimation = object->mAnimations[animId];
  }

  for (int i = 0; i < nodes.size(); i++) {
    globalNode[i] = transforms[i];
    auto it = boneMap.find(nodes[i]->mName.C_Str());
    if (it != boneMap.end()) {
      boneMatrix[it->second.id] = transforms[i] * it->second.offset;
    }
  }

  // reposition after animating a frame
  if (animate) {
    updateAnimation(0.0f);
  }
  bmin = glm::vec3(FLT_MAX);
  bmax = glm::vec3(-FLT_MAX);
  int start = 0;

  for (int m = 0; m < object->mNumMeshes; m++) {
    int end = start + object->mMeshes[m]->mNumVertices;
    for (int i = start; i < end; i++) {
      const Vertex &v = vertices[i];
      glm::mat4 xf = globalNode[nodeMesh[m]];
      if (meshSkin[m]) {
        glm::vec4 w = v.boneWeight;
        float sum = w.x + w.y + w.z + w.w;
        w = sum > 0.0f ? w / sum : glm::vec4(1, 0, 0, 0);
        xf = boneMatrix[v.boneID.x] * w.x + boneMatrix[v.boneID.y] * w.y + boneMatrix[v.boneID.z] * w.z + boneMatrix[v.boneID.w] * w.w;
      }
      glm::vec3 p = glm::vec3(xf * glm::vec4(v.Position, 1.0f));
      bmin = glm::min(bmin, p);
      bmax = glm::max(bmax, p);
    }
    start = end;
  }

  // get center and scale amounts for scale and look
  glm::vec3 center = (bmin + bmax) * 0.5f;
  float scaleAmount = 2.0f / std::max({(bmax - bmin).x, (bmax - bmin).y, (bmax - bmin).z});

  // model setup vao vbo
  GLuint vao, vbo;
  glGenVertexArrays(1, &vao);
  glGenBuffers(1, &vbo);
  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, Normal));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, TexCoords));
  glEnableVertexAttribArray(2);
  glVertexAttribIPointer(3, 4, GL_INT, sizeof(Vertex), (void *)offsetof(Vertex, boneID));
  glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, boneWeight));
  glEnableVertexAttribArray(4);
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, Colour));
  glEnableVertexAttribArray(5);

  GLuint ebo;
  glGenBuffers(1, &ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, index.size() * sizeof(unsigned int), index.data(), GL_STATIC_DRAW);
  glBindVertexArray(0);
  glUseProgram(program);
  glUniform4f(glGetUniformLocation(program, "basecol"), basecol.x, basecol.y, basecol.z, 1.f);
  glUniform3f(glGetUniformLocation(program, "lightdir"), lightdir.x, lightdir.y, lightdir.z);
  glUniform1i(glGetUniformLocation(program, "textureSampler"), 0);
  glUniform1i(glGetUniformLocation(program, "shadow"), shadow);

  GLuint modelLoc = glGetUniformLocation(program, "model");
  GLuint mvpLoc = glGetUniformLocation(program, "mvp");
  GLint hasTextureLoc = glGetUniformLocation(program, "hasTexture");

  // vao and vbo for sky shaders, and make them span the full screen
  GLuint skyVao, skyVbo;
  float screenFull[] = {-1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f};
  glGenVertexArrays(1, &skyVao);
  glGenBuffers(1, &skyVbo);
  glBindVertexArray(skyVao);
  glBindBuffer(GL_ARRAY_BUFFER, skyVbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(screenFull), screenFull, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);

  // noise for some sky shaders
  GLuint noiseTex[noiseChannels];
  glGenTextures(4, noiseTex);
  std::vector<unsigned char> noise(256 * 256 * noiseChannels);
  for (int i = 0; i < noiseChannels; i++) {
    for (auto &b : noise) {
      b = static_cast<unsigned char>(rand() & 0xFF);
    }
    for (int y = 0; y < 256; y++)
      for (int x = 0; x < 256; x++) {
        int here = (y * 256 + x) * 4;
        int from = (((y - 17) & 255) * 256 + ((x - 37) & 255)) * 4;
        noise[here + 1] = noise[from];
        noise[here + 3] = noise[from + 2];
      }
    glBindTexture(GL_TEXTURE_2D, noiseTex[i]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, noise.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  }

  if (skyProgram != 0 && skybounce == 0) {
    // get loop time
    skyLoopTime = findSkyLoop(skyProgram, skyVao, noiseTex);
    glViewport(0, 0, width, height);
  }

  bool closed = false;                                   // ffmpeg stream closed
  std::vector<unsigned char> pixels(width * height * 4); // pixels list

  //  ffmpreg
  std::string command =
      "ffmpeg -y -f rawvideo -pixel_format rgba -video_size " +
      std::to_string(width) + "x" + std::to_string(height) +
      " -framerate 60 -i - -vf "
      "\"vflip,fps=30,eq=contrast=" +
      std::to_string(contrast) + ":brightness=" + std::to_string(lighten) +
      ","
      "split[s0][s1];"
      "[s0]palettegen=reserve_transparent=1[p];"
      "[s1][p]paletteuse=alpha_threshold=128\" "
      "assets/out/" +
      name + ".gif";

  auto fpipe = popen(command.c_str(), "w");
  int fps = 60;
  int frame = 0;

  // use looptime
  loopTime = std::max(loopTime, 1.0f / fps);
  int loopFrames = static_cast<int>(std::round(loopTime * fps));
  loopTime = loopFrames / static_cast<float>(fps);

  float turns = speed;
  if (turns == 0.0f && speed != 0.0f) {
    turns = speed > 0.0f ? 1.0f : -1.0f;
  }
  if (animationSpeed != 0.0f) {
    float plays = animationSpeed;
    animationSpeed = plays != 0.0f ? plays : (animationSpeed > 0 ? 1.0f : -1.0f);
  }

  float skyTime;

  std::vector<Vertex> pointmorph = vertices;

  // main loop
  while (running) {

    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>())
        running = false;
    }

    // clear with bgcol (cosmetic unless bg is set to opaque)
    glBindFramebuffer(GL_FRAMEBUFFER, msFbo);
    glClearColor(bgCol.r, bgCol.g, bgCol.b, static_cast<float>(trans));
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float timeelapsed = frame / static_cast<float>(fps);
    if (frame >= loopFrames || glm::length(displacement) * timeelapsed > maxDisplacement || glm::length(location + displacement * timeelapsed) < minDisplacement) {
      // frame = 0;
      if (!closed && render == 1) {
        closed = true;
        std::thread([fpipe]() { pclose(fpipe); }).detach();
      }
    }

    float phase = timeelapsed / loopTime;
    float angle = phase * turns * 2.0f * glm::pi<float>();

    if (animate) {
      updateAnimation(phase);
    }

    if (animate && currentAnimation && currentAnimation->mNumMorphMeshChannels > 0) {

      // count channels
      const aiMeshMorphAnim *channel = currentAnimation->mMorphMeshChannels[0];
      int k = 0;
      while (k + 1 < channel->mNumKeys && channel->mKeys[k + 1].mTime <= animationTime) {
        k++;
      }
      // clamp
      int next = std::min(k + 1, (int)channel->mNumKeys - 1);
      double span = channel->mKeys[next].mTime - channel->mKeys[k].mTime;
      float f = span > 0 ? glm::clamp(float((animationTime - channel->mKeys[k].mTime) / span), 0.0f, 1.0f) : 0.0f;

      int first = 0;
      for (int m = 0; m < object->mNumMeshes; m++) {
        const aiMesh *mesh = object->mMeshes[m];
        for (int i = 0; mesh->mNumAnimMeshes && i < mesh->mNumVertices; i++) {

          glm::vec3 base = vertices[first + i].Position;
          glm::vec3 p = base;

          for (int j = 0; j < channel->mKeys[k].mNumValuesAndWeights; j++) {
            int t = channel->mKeys[k].mValues[j];
            float w = (1.f - f) * static_cast<float>(channel->mKeys[k].mWeights[j]);
            if (w == 0.0f || t >= mesh->mNumAnimMeshes) {
              continue;
            }
            aiVector3D v = mesh->mAnimMeshes[t]->mVertices[i];
            p += w * (glm::vec3(v.x, v.y, v.z) - base);
          }

          for (int j = 0; j < channel->mKeys[next].mNumValuesAndWeights; j++) {
            int t = channel->mKeys[next].mValues[j];
            float w = (f) * static_cast<float>(channel->mKeys[next].mWeights[j]);
            if (w == 0.0f || t >= mesh->mNumAnimMeshes) {
              continue;
            }
            aiVector3D v = mesh->mAnimMeshes[t]->mVertices[i];
            p += w * (glm::vec3(v.x, v.y, v.z) - base);
          }
          pointmorph[first + i].Position = p;
        }
        first += mesh->mNumVertices;
      }
      glBindBuffer(GL_ARRAY_BUFFER, vbo);
      glBufferSubData(GL_ARRAY_BUFFER, 0, pointmorph.size() * sizeof(Vertex), pointmorph.data());
    }

    // rotation
    glm::mat4 model = glm::rotate(glm::mat4(1.0f), axisAngle, axisOffset) *
                      glm::rotate(glm::mat4(1.0f), angle, axis) *
                      glm::scale(glm::mat4(1.0f), glm::vec3(scaleAmount)) *
                      glm::translate(glm::mat4(1.0f), -center);

    // dispalcement and camera orbit
    float camAngle = phase * camSpeed * 2.0f * glm::pi<float>();
    glm::mat4 orbit(1.0f);
    if (glm::length(camAxis) > 0.0f) {
      orbit = glm::rotate(glm::mat4(1.0f), -camAngle, glm::normalize(camAxis));
    }
    glm::vec3 eye = location + displacement * timeelapsed;
    glm::mat4 view = glm::lookAt(eye, eye + glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0)) * orbit;
    // fov
    glm::mat4 proj = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
    // transforamtion
    glm::mat4 mvp = proj * view * model;

    // sky
    if (skyProgram != 0) {
      // hacky fix ig
      if (skybounce) {
        skyTime = skyLoopSpeed * (skybouncelinear ? 1.0f - std::abs(2.0f * phase - 1.0f) : 0.5f * (1.0f - std::cos(2.0f * glm::pi<float>() * phase)));
      } else if (skyLoopTime > 0.0f) {
        skyTime = phase * skyLoopSpeed * skyLoopTime;
      } else {
        skyTime = timeelapsed * skyLoopSpeed;
      }

      glDisable(GL_BLEND);
      glDepthMask(GL_FALSE);
      glDisable(GL_DEPTH_TEST);
      glUseProgram(skyProgram);
      glBindVertexArray(skyVao);
      for (int i = 0; i < noiseChannels; i++) {
        std::string name = "iChannel" + std::to_string(i);
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, noiseTex[i]);
        glUniform1i(glGetUniformLocation(skyProgram, name.c_str()), i);
      }
      glActiveTexture(GL_TEXTURE0);

      glUniform3f(glGetUniformLocation(skyProgram, "iResolution"), static_cast<float>(width), static_cast<float>(height), 1.0f);
      glUniform1f(glGetUniformLocation(skyProgram, "iTime"), skyTime);
      glUniform4f(glGetUniformLocation(skyProgram, "iMouse"), phase * camSpeed * static_cast<float>(width), static_cast<float>(height) * 0.5f, 1.0f, 1.0f);
      glDrawArrays(GL_TRIANGLES, 0, 3);

      glDepthMask(GL_TRUE);
      glEnable(GL_DEPTH_TEST);
      glEnable(GL_BLEND);

      glm::vec3 skyLightCol(0.0f);
      if (!skycols.empty()) {
        int index = static_cast<int>(std::round(skyTime / stepTime));
        index = std::clamp(index, 0, static_cast<int>(skycols.size()) - 1);
        skyLightCol = skycols[index];
      }
      lightcol = skyLightCol;
    }

    // object
    glUseProgram(program);
    glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(mvp));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glBindVertexArray(vao);
    glUniform3f(glGetUniformLocation(program, "lightcol"), lightcol.r, lightcol.g, lightcol.b);

    glm::mat4 tf = glm::rotate(glm::mat4(1.0f), axisAngle, axisOffset) *
                   glm::rotate(glm::mat4(1.0f), angle, axis) *
                   glm::scale(glm::mat4(1.0f), glm::vec3(scaleAmount)) *
                   glm::translate(glm::mat4(1.0f), -center);

    // draw triangles in every mesh
    //
    if (pointCloud) {
      glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
    }

    glPointSize(pointSize);
    for (int m = 0; m < meshIndex.size(); m++) {
      if (meshTextureTrans[m]) {
        continue;
      }

      glm::mat4 meshModel = meshSkin[m] ? tf : tf * globalNode[nodeMesh[m]];
      glm::mat4 meshMvp = proj * view * meshModel;
      glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(meshMvp));
      glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(meshModel));
      glUniform1i(glGetUniformLocation(program, "skinned"), meshSkin[m] ? 1 : 0);

      if (meshSkin[m]) {
        glUniformMatrix4fv(glGetUniformLocation(program, "boneMatrix"), bonenumber, GL_FALSE, glm::value_ptr(boneMatrix[0]));
      }

      int f = meshIndex[m];
      int l;
      if (m + 1 < meshIndex.size()) {
        l = meshIndex[m + 1];
      } else {
        l = index.size();
      }
      glBindTexture(GL_TEXTURE_2D, meshTexture[m]);
      glUniform1i(hasTextureLoc, meshTexture[m] != 0 && texEnable);
      glUniform1i(glGetUniformLocation(program, "unlit"), meshUnlit[m] && texEnable);
      if (mesh2Sided[m])
        glDisable(GL_CULL_FACE);
      else
        glEnable(GL_CULL_FACE);
      glUniform3fv(glGetUniformLocation(program, "emissive"), 1, glm::value_ptr(meshEmissive[m]));
      glDrawElements(meshPoints[m] ? GL_POINTS : GL_TRIANGLES, l - f, GL_UNSIGNED_INT, (void *)(size_t)(f * 4));
    }
    glDepthMask(GL_FALSE);
    // draw transparent ones
    for (int m = 0; m < meshIndex.size(); m++) {
      if (meshTextureTrans[m]) {

        glm::mat4 meshModel = meshSkin[m] ? tf : tf * globalNode[nodeMesh[m]];
        glm::mat4 meshMvp = proj * view * meshModel;
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(meshMvp));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(meshModel));
        glUniform1i(glGetUniformLocation(program, "skinned"), meshSkin[m] ? 1 : 0);

        if (meshSkin[m]) {
          glUniformMatrix4fv(glGetUniformLocation(program, "boneMatrix"), bonenumber, GL_FALSE, glm::value_ptr(boneMatrix[0]));
        }

        int f = meshIndex[m];
        int l;
        if (m + 1 < meshIndex.size()) {
          l = meshIndex[m + 1];
        } else {
          l = index.size();
        }
        glBindTexture(GL_TEXTURE_2D, meshTexture[m]);
        glUniform1i(hasTextureLoc, meshTexture[m] != 0 && texEnable);
        glUniform1i(glGetUniformLocation(program, "unlit"), meshUnlit[m] && texEnable);
        if (mesh2Sided[m]) {
          glDisable(GL_CULL_FACE);
        } else {
          glEnable(GL_CULL_FACE);
        }

        glUniform3fv(glGetUniformLocation(program, "emissive"), 1, glm::value_ptr(meshEmissive[m]));
        glDrawElements(meshPoints[m] ? GL_POINTS : GL_TRIANGLES, l - f, GL_UNSIGNED_INT, (void *)(size_t)(f * 4));
      }
    }
    glDepthMask(GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_CULL_FACE);

    glBindVertexArray(0);

    // post processing
    glBindFramebuffer(GL_READ_FRAMEBUFFER, msFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, sceneFbo);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUseProgram(postProgram);
    glBindVertexArray(skyVao);

    // set params
    glUniform1i(glGetUniformLocation(postProgram, "sceneTex"), 0);
    glUniform1i(glGetUniformLocation(postProgram, "depthTex"), 1);
    glUniform1f(glGetUniformLocation(postProgram, "aoStrength"), aoStrength);
    glUniform1i(glGetUniformLocation(postProgram, "aoTex"), 3);
    glUniform1f(glGetUniformLocation(postProgram, "aoRadius"), aoRadius);
    glUniform1f(glGetUniformLocation(postProgram, "glowStrength"), glowStrength);
    glUniform1f(glGetUniformLocation(postProgram, "glowThreshold"), glowThreshold);
    glUniform1i(glGetUniformLocation(postProgram, "bloomTex"), 2);
    glUniform1f(glGetUniformLocation(postProgram, "projScale"), proj[1][1] * height * 0.5f);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, depthTex);
    glActiveTexture(GL_TEXTURE0);

    // ambient occlusion
    glBindFramebuffer(GL_FRAMEBUFFER, aoFbo);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    glUniform1i(glGetUniformLocation(postProgram, "mode"), 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // blur
    glBindFramebuffer(GL_FRAMEBUFFER, aoBlurFbo);
    glBindTexture(GL_TEXTURE_2D, aoTex);
    glUniform1i(glGetUniformLocation(postProgram, "mode"), 3);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, aoBlurTex);
    glActiveTexture(GL_TEXTURE0);

    // bloom
    glBindFramebuffer(GL_FRAMEBUFFER, bloomFbo);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    glUniform1i(glGetUniformLocation(postProgram, "mode"), 1);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, bloomTex);
    glGenerateMipmap(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);

    // glow w tex

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDrawBuffer(GL_BACK);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    glUniform1i(glGetUniformLocation(postProgram, "mode"), 2);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);

    // write pixel data to ffmpeg (the goat)
    if (!closed && render == 1) {
      glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
      fwrite(pixels.data(), 1, pixels.size(), fpipe);
    }
    window.display();
    frame++;
  }
  // close incase preclosed
  if (!closed && render == 1) {
    closed = true;
    pclose(fpipe);
  }
  // free buffers and shaders
  glDeleteVertexArrays(1, &skyVao);
  glDeleteBuffers(1, &skyVbo);
  glDeleteProgram(skyProgram);
  glDeleteVertexArrays(1, &vao);
  glDeleteBuffers(1, &vbo);
  glDeleteBuffers(1, &ebo);
  glDeleteProgram(program);
  return 0;
}
