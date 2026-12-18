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
#include <fstream>
#include <glad/glad.h>
#include <glm/detail/qualifier.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/matrix.hpp>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

// for windows (may or may not work i dont have windows)
#ifdef _WIN32
#define POPEN(cmd, mode) _popen(cmd, mode "b")
#define PCLOSE(pipe) _pclose(pipe)
#else
#define POPEN(cmd, mode) popen(cmd, mode)
#define PCLOSE(pipe) pclose(pipe)
#endif

// function for creating shader program
// ty learnopengl
GLuint createShaderProgram(const std::string &vertexShaderPath,
                           const std::string &fragmentShaderPath) {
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
      "uniform sampler2D iChannel0;\n" +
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

// get loop time
float findSkyLoop(GLuint skyProgram, GLuint skyVao, GLuint noiseTex) {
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
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           tex[i], 0);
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
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, noiseTex);
    glUniform1i(glGetUniformLocation(skyProgram, "iChannel0"), 0);
    glUniform3f(glGetUniformLocation(skyProgram, "iResolution"), (float)size,
                (float)size, 1.0f);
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
    glReadPixels(0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE,
                 startFrame.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    renderAt(t, fb[1]);
    glBindFramebuffer(GL_FRAMEBUFFER, fb[1]);
    glReadPixels(0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE,
                 currentFrame.data());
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
      diff +=
          std::abs((int)startFrame[i * 4 + 0] - (int)currentFrame[i * 4 + 0]);
      diff +=
          std::abs((int)startFrame[i * 4 + 1] - (int)currentFrame[i * 4 + 1]);
      diff +=
          std::abs((int)startFrame[i * 4 + 2] - (int)currentFrame[i * 4 + 2]);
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
  std::cout << "Suitable match not found" << bestMatch << bestMatchTime
            << std::endl;
  return bestMatchTime;
}

// struct for each vertex for the glb loader
struct Vertex {
  glm::vec3 Position;
  glm::vec3 Normal;
  glm::vec2 TexCoords;
};

sf::Font font("assets/VCR_OSD_MONO.ttf");

// the gui genuinely took longer than  the renderer
// struct for the gui buttons
struct option {
  int btnNo;                        // no of buttons
  sf::Text prompt = sf::Text(font); // text
  char type;                        // type (for bool check etc)
  float *fptr[3] = {nullptr, nullptr,
                    nullptr}; // float pointer nullptr so can check if ptrs
  int *iptr = nullptr;        // int pointer
  sf::Text t[3] = {sf::Text(font), sf::Text(font), sf::Text(font)}; // texts
  sf::RectangleShape shape; // box itself
  sf::RectangleShape c[3];  // field box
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
  o.t[0].setString(std::to_string(*ptr).substr(0, 5));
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
  o.t[0].setString(std::to_string(*o.fptr[0]).substr(0, 5));
  o.t[1].setString(std::to_string(*o.fptr[1]).substr(0, 5));
  o.t[2].setString(std::to_string(*o.fptr[2]).substr(0, 5));
  options.push_back(o);
}
void startBtn() {
  option o;
  o.btnNo = 0;
  o.type = 's';
  o.prompt.setString("START RENDER");
  options.push_back(o);
}

// i give up on model animations and proper sky sync
//  main
int main() {
  // vars
  bool running = true;
  float border = 5.f;
  float skyLoopTime;
  std::string name = "okuu.glb";

  std::vector<std::string> glbs;
  std::vector<sf::RectangleShape> glbrects;
  std::vector<sf::Text> glbtext;

  sf::Color col(200, 200, 200, 255);
  sf::Color coldark(50, 50, 50, 255);
  sf::Color colhover(100, 100, 100, 255);
  sf::RenderWindow windowpre(sf::VideoMode({800, 800}), "Setup",
                             sf::Style::Titlebar | sf::Style::Close);

  Assimp::Importer importer;

  windowpre.clear(sf::Color::Black);
  windowpre.display();
  windowpre.setMaximumSize(sf::Vector2u{800, 800});
  windowpre.setMinimumSize(sf::Vector2u{800, 800});
  // get all files in directory and display
  for (const auto &entry : std::filesystem::directory_iterator(
           std::string(std::filesystem::current_path()) +
           std::string("/assets/in/"))) {
    if (!importer.IsExtensionSupported(entry.path().extension().string())) {
      continue;
    }
    glbs.push_back(entry.path().filename().string());
    glbrects.push_back(sf::RectangleShape({600, 0}));
    glbtext.push_back(sf::Text(font, entry.path().filename().string(), 0));
  }

  float rat = (800 / static_cast<float>(glbs.size()));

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
  auto axis = glm::vec3(0.5f, 0.7f, 0.3f);
  float speed = 2.0f;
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

  // add all buttons
  btnFloat("Rotation Speed", &speed);
  btnVec("Rotation Axis", &axis);
  btnFloat("FOV", &fov);
  btnVec("View Offset", &location);
  btnVec("Offset per Frame", &displacement);
  btnFloat("Max displacement", &maxDisplacement);
  btnFloat("Minimum displacement", &minDisplacement);
  btnBool("Enable Model Texture", &texEnable);
  btnVec("Base Model Colour", &basecol);
  btnVec("Light Offset", &lightdir);
  btnBool("Opaque Background in Gif", &trans);
  btnVec("Background Colour", &bgCol);
  btnBool("Sky Shader bounce", &skybounce);
  btnFloat("Sky Bounce Speed", &skyLoopSpeed);
  btnVec("Light Colour", &lightcol);
  btnBool("Use Sky Shader Light", &skylight);
  btnFloat("Lighten Amount", &lighten);
  btnFloat("Contrast Amount", &contrast);
  btnInt("Window Width", &width);
  btnInt("Window Height", &height);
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

      options[i].t[j].setCharacterSize(std::min(20.f, 100.f));
      options[i].t[j].setFillColor(sf::Color::White);
      options[i].t[j].setPosition(
          {x + 10.f, pos.y + (rat - std::min(rat, 100.f)) * 0.4f});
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
        int option = std::clamp(static_cast<int>(pos / 800 * glbs.size()), 0,
                                static_cast<int>(glbs.size() - 1));
        std::cout << option << std::endl;
        std::cout << glbs[option] << std::endl;
        name = glbs[option];
        running = false;
      }
    }
    // render buttons
    for (int rect = 0; rect < glbrects.size(); rect++) {
      if (std::clamp(static_cast<int>(static_cast<float>(
                                          sf::Mouse::getPosition(windowpre).y) /
                                      800 * glbs.size()),
                     0, static_cast<int>(glbs.size() - 1)) == rect) {
        glbrects[rect].setFillColor(colhover);
        glbrects[rect].setOutlineColor(coldark);
      } else {
        glbrects[rect].setFillColor(sf::Color::Black);
        glbrects[rect].setOutlineColor(col);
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
  skies.push_back("NONE");
  skyrects.push_back(sf::RectangleShape({600, 0}));
  skytext.push_back(sf::Text(font, "NONE", 0));

  for (const auto &entry : std::filesystem::directory_iterator(
           std::string(std::filesystem::current_path()) +
           std::string("/assets/shaders/"))) {
    if (entry.path().filename().extension().string() != ".frag") {
      continue;
    }
    skies.push_back(entry.path().filename().string());
    skyrects.push_back(sf::RectangleShape({600, 0}));
    skytext.push_back(sf::Text(font, entry.path().filename().string(), 0));
  }

  rat = 800.f / skies.size();

  // init glb renderables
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
        int option = std::clamp(static_cast<int>(pos / 800 * skies.size()), 0,
                                static_cast<int>(skies.size() - 1));
        std::cout << option << std::endl;
        std::cout << skies[option] << std::endl;
        skyname = skies[option];
        running = false;
      }
    }
    // render buttons
    for (int rect = 0; rect < skyrects.size(); rect++) {
      if (std::clamp(static_cast<int>(static_cast<float>(
                                          sf::Mouse::getPosition(windowpre).y) /
                                      800 * skies.size()),
                     0, static_cast<int>(skies.size() - 1)) == rect) {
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
    sf::Vector2f mousePos =
        windowpre.mapPixelToCoords(sf::Mouse::getPosition(windowpre));
    windowpre.clear(sf::Color::Black);

    while (const std::optional event = windowpre.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        return 0;
      }
      // select button / flip boolean button / start render / type into selected
      if (const auto *mouseBtn =
              event->getIf<sf::Event::MouseButtonPressed>()) {

        if (mouseBtn->button == sf::Mouse::Button::Left) {
          sf::Vector2f mpos =
              windowpre.mapPixelToCoords(sf::Mouse::getPosition(windowpre));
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
                    *options[op].iptr =
                        std::stoi(options[op].t[0].getString().toAnsiString());
                  } else if (*options[op].fptr != nullptr) {
                    for (int bo = 0; bo < options[op].btnNo; bo++) {
                      *options[op].fptr[bo] = std::stof(
                          options[op].t[bo].getString().toAnsiString());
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
          std::string value =
              options[selectedOption]
                  .t[selectedBox]
                  .getString()
                  .toAnsiString(); // holy nest something abt deprecated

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
          } else if ((character >= '0' && character <= '9') ||
                     character == '.' || character == '-') {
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

  windowpre.close();
  running = true;
  // window setup
  sf::ContextSettings settings{.depthBits = 24,
                               .stencilBits = 8,
                               .antiAliasingLevel = 4,
                               .majorVersion = 4,
                               .minorVersion = 6,
                               .attributeFlags = sf::ContextSettings::Core};
  sf::Window window(sf::VideoMode({static_cast<uint32_t>(width),
                                   static_cast<uint32_t>(height)}),
                    "3D renderer", sf::Style::Default, sf::State::Windowed,
                    settings);

  window.setMaximumSize(
      sf::Vector2u{static_cast<uint>(width), static_cast<uint>(height)});
  window.setMinimumSize(
      sf::Vector2u{static_cast<uint>(width), static_cast<uint>(height)});
  window.setVerticalSyncEnabled(true);
  auto size = window.getSize();
  float aspect = static_cast<float>(size.x) / static_cast<float>(size.y);

  // opengl setup
  if (!gladLoadGL()) {
    std::cerr << "Failed to initialize GL\n";
    return -1;
  }
  glEnable(GL_DEPTH_TEST);
  // enable alpha
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  GLuint program =
      createShaderProgram("assets/vertex.glsl", "assets/fragment.glsl");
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

  // 3d model loader w assimp
  const aiScene *object = importer.ReadFile(
      "assets/in/" + name, aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                               aiProcess_JoinIdenticalVertices);

  // so all meshes keep relative transform
  std::vector<glm::mat4> meshTransforms(object->mNumMeshes,
                                        glm::mat4(1.0f)); // placehold
  std::vector<const aiNode *> nodes = {object->mRootNode};
  std::vector<glm::mat4> transforms = {
      glm::transpose(glm::make_mat4(&object->mRootNode->mTransformation.a1))};

  // loop over nodes
  for (int i = 0; i < nodes.size(); i++) {
    const aiNode *node = nodes[i];
    const glm::mat4 world = transforms[i];

    // meshes in node
    for (int m = 0; m < node->mNumMeshes; m++) {
      meshTransforms[node->mMeshes[m]] = world;
    }

    for (int child = 0; child < node->mNumChildren; child++) {
      const aiNode *c = node->mChildren[child];
      nodes.push_back(c);
      transforms.push_back(
          world * glm::transpose(glm::make_mat4(&c->mTransformation.a1)));
    }
  }

  std::vector<Vertex> vertices;
  std::vector<unsigned int> index;

  // for multiple textures
  std::vector<int> meshIndex;
  std::vector<unsigned> meshTexture;

  // min and max sizes for scaling down
  glm::vec3 bmin(FLT_MAX);
  glm::vec3 bmax(-FLT_MAX);

  // materials and whether they are transparent (render transparent after so
  // they dont block models behind due to depth)
  std::vector<GLuint> materialTextures(object->mNumMaterials, 0);
  std::vector<bool> materialTexturesTrans(object->mNumMaterials, false);

  // loop over materials
  for (unsigned mi = 0; mi < object->mNumMaterials; mi++) {
    aiMaterial *mat = object->mMaterials[mi];
    aiString texPath;
    sf::Image img; // use sfml image to add texture
    bool valid = false;
    aiColor4D color = aiColor4D(1, 1, 1, 1);

    // if base color or diffuse texture
    if (mat->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS ||
        mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
      std::string texturePath = texPath.C_Str();

      if (!texturePath.empty() && texturePath[0] == '*') {
        // start afer *
        auto *t = object->mTextures[std::stoi(texturePath.substr(1))];
        valid = img.loadFromMemory(t->pcData, t->mWidth);
        std::cout << "SUCCESS" << std::endl;
      } else {
        std::cout << "TEXTURE NOT FOUND, TRYING FILE"
                  << "assets/in/" + texturePath << std::endl;
        valid =
            img.loadFromFile("assets/in/" + texturePath); // probably wont work
      }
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
      img.resize({1, 1}, sf::Color(static_cast<uint8_t>(color.r * 255.0f),
                                   static_cast<uint8_t>(color.g * 255.0f),
                                   static_cast<uint8_t>(color.b * 255.0f),
                                   static_cast<uint8_t>(color.a * 255.0f)));
      valid = true;
    }

    if (valid) { // see if atleast one method works

      auto p = img.getPixelsPtr();
      for (int i = 0; i < (img.getSize().x * img.getSize().y); i++) {
        // get alpha of pixel and see if below 255
        if (p[i * 4 + 3] < 255) {
          materialTexturesTrans[mi] = true;
          break;
        }
      }

      img.flipVertically(); // otherwise it becomes evil
      GLuint tex;
      glGenTextures(1, &tex);
      glBindTexture(GL_TEXTURE_2D, tex);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.getSize().x, img.getSize().y,
                   0, GL_RGBA, GL_UNSIGNED_BYTE, img.getPixelsPtr());
      glGenerateMipmap(GL_TEXTURE_2D);
      materialTextures[mi] = tex;
    }
  }

  std::vector<bool> meshTextureTrans;
  // loop over meshes
  for (int m = 0; m < object->mNumMeshes; m++) {
    meshIndex.push_back((int)index.size());
    const aiMesh *mesh = object->mMeshes[m];
    int base = static_cast<unsigned int>(vertices.size());

    // use transforms for relative positions
    glm::mat4 xform = meshTransforms[m];
    glm::mat3 nrmMat = glm::inverseTranspose(glm::mat3(xform));

    // loop over vertices
    for (int i = 0; i < mesh->mNumVertices; i++) {
      Vertex vert;
      // apply transformations like position scale texture coordinates etc
      glm::vec3 pos = {mesh->mVertices[i].x, mesh->mVertices[i].y,
                       mesh->mVertices[i].z};
      vert.Position = glm::vec3(xform * glm::vec4(pos, 1.0f));
      bmin = glm::min(bmin, vert.Position);
      bmax = glm::max(bmax, vert.Position);
      vert.Normal =
          mesh->mNormals
              ? glm::normalize(nrmMat * glm::vec3(mesh->mNormals[i].x,
                                                  mesh->mNormals[i].y,
                                                  mesh->mNormals[i].z))
              : glm::vec3(0.0f, 1.0f, 0.0f);
      vert.TexCoords = mesh->mTextureCoords[0]
                           ? glm::vec2(mesh->mTextureCoords[0][i].x,
                                       mesh->mTextureCoords[0][i].y)
                           : glm::vec2(0.0f);
      // add to vertices list
      vertices.push_back(vert);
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
  }

  // get center and scale amounts for scale and look
  glm::vec3 center = (bmin + bmax) * 0.5f;
  float scaleAmount =
      2.0f / std::max({(bmax - bmin).x, (bmax - bmin).y, (bmax - bmin).z});

  // model setup vao vbo
  GLuint vao, vbo;
  glGenVertexArrays(1, &vao);
  glGenBuffers(1, &vbo);
  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
               vertices.data(), GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, Normal));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, TexCoords));
  glEnableVertexAttribArray(2);

  GLuint ebo;
  glGenBuffers(1, &ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, index.size() * sizeof(unsigned int),
               index.data(), GL_STATIC_DRAW);
  glBindVertexArray(0);
  glUseProgram(program);
  glUniform3f(glGetUniformLocation(program, "basecol"), basecol.x, basecol.y,
              basecol.z);
  glUniform3f(glGetUniformLocation(program, "lightdir"), lightdir.x, lightdir.y,
              lightdir.z);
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
  GLuint noiseTex;
  std::vector<unsigned char> noise(256 * 256);
  for (auto &b : noise)
    b = static_cast<unsigned char>(rand() & 0xFF);
  glGenTextures(1, &noiseTex);
  glBindTexture(GL_TEXTURE_2D, noiseTex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 256, 256, 0, GL_RED, GL_UNSIGNED_BYTE,
               noise.data());

  if (skyProgram != 0 && skybounce == 0) {
    // get loop time
    skyLoopTime = findSkyLoop(skyProgram, skyVao, noiseTex);
    glViewport(0, 0, width, height);
  }

  bool closed = false;                                   // ffmpeg stream closed
  std::vector<unsigned char> pixels(width * height * 4); // pixels list

  //"""" is due to nvim wrapping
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
  float skyLoop = (speed != 0.0f) ? (2.0f * glm::pi<float>() / speed) : 0.0f;
  float skyTime;

  // TO DO :  ADD MODEL ANIMATIONS? / SKY SHADERS LIGHT / SKY SHADERS SYNC
  // main loop
  while (running) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>())
        running = false;
    }

    // clear with bgcol (cosmetic unless bg is set to opaque)
    glClearColor(bgCol.r, bgCol.g, bgCol.b, static_cast<float>(trans));
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // get frame
    float timeelapsed = static_cast<float>(frame) / static_cast<float>(fps);
    float angle = timeelapsed * speed;

    // check if too close/far or perfect loop (angle = intial angle)
    if ((glm::length(displacement) * timeelapsed > maxDisplacement ||
         (glm::length(location + (displacement * timeelapsed)) <
          minDisplacement)) ||
        ((angle >= 2.0f * glm::pi<float>()) &&
         glm::length(displacement) == 0)) {
      // running = false;
      frame = 0;
      timeelapsed = 0.0f;
      angle = 0.0f;
      if (!closed && render == 1) {
        closed = true;
        std::thread([fpipe]() {
          pclose(fpipe);
        }).detach(); // dont halt rendering for gif creation
      }
    }

    // rotation
    glm::mat4 model = glm::rotate(glm::mat4(1.0f), angle, axis) *
                      glm::scale(glm::mat4(1.0f), glm::vec3(scaleAmount)) *
                      glm::translate(glm::mat4(1.0f), -center);
    // dispalcement
    glm::mat4 view = glm::lookAt(
        location + (displacement * timeelapsed),
        location + (displacement * timeelapsed) +
            glm::vec3(0.0f, 0.0f, -1.0f), // towards center without rotation
        glm::vec3(0.0f, 1.0f, 0.0));
    // fov
    glm::mat4 proj = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
    // transforamtion
    glm::mat4 mvp = proj * view * model;

    // sky
    if (skyProgram != 0) {
      // hacky fix ig
      if (skybounce) {
        skyTime = skyLoopSpeed * 0.5f *
                  (1.0f - std::cos(2.0f * glm::pi<float>() *
                                   std::fmod(timeelapsed, skyLoop) / skyLoop));
      } else if (skyLoopSpeed == 1 && skyLoopTime > 0.0f && skyLoop > 0.0f &&
                 glm::length(displacement) == 0) {
        skyTime = std::fmod(timeelapsed, skyLoop) * (skyLoopTime / skyLoop);
      } else {
        skyTime = frame * skyLoopSpeed;
      }

      glDisable(GL_BLEND);
      glDepthMask(GL_FALSE);
      glDisable(GL_DEPTH_TEST);
      glUseProgram(skyProgram);
      glBindVertexArray(skyVao);
      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, noiseTex);
      glUniform1i(glGetUniformLocation(skyProgram, "iChannel0"), 0);
      glUniform3f(glGetUniformLocation(skyProgram, "iResolution"),
                  static_cast<float>(width), static_cast<float>(height), 1.0f);
      glUniform1f(glGetUniformLocation(skyProgram, "iTime"), skyTime);
      glUniform4f(glGetUniformLocation(skyProgram, "iMouse"), 0.0f, 0.0f, 0.0f,
                  0.0f);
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
    glUniform3f(glGetUniformLocation(program, "lightcol"), lightcol.r,
                lightcol.g, lightcol.b);
    // draw triangles in every mesh
    for (int m = 0; m < meshIndex.size(); m++) {
      if (meshTextureTrans[m]) {
        continue;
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
      glDrawElements(GL_TRIANGLES, l - f, GL_UNSIGNED_INT,
                     (void *)(size_t)(f * 4));
    }
    // draw transparent ones
    glDepthMask(GL_FALSE);
    for (int m = 0; m < meshIndex.size(); m++) {
      if (meshTextureTrans[m]) {
        int f = meshIndex[m];
        int l;
        if (m + 1 < meshIndex.size()) {
          l = meshIndex[m + 1];
        } else {
          l = index.size();
        }
        glBindTexture(GL_TEXTURE_2D, meshTexture[m]);
        glUniform1i(hasTextureLoc, meshTexture[m] != 0 && texEnable);
        glDrawElements(GL_TRIANGLES, l - f, GL_UNSIGNED_INT,
                       (void *)(size_t)(f * 4));
      }
    }
    glDepthMask(GL_TRUE);

    glBindVertexArray(0);

    // write pixel data to ffmpeg (the goat)
    if (!closed && render == 1) {
      glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE,
                   pixels.data());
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
  glDeleteVertexArrays(1, &vao);
  glDeleteBuffers(1, &vbo);
  glDeleteProgram(skyProgram);
  glDeleteVertexArrays(1, &vao);
  glDeleteBuffers(1, &vbo);
  glDeleteBuffers(1, &ebo);
  glDeleteProgram(program);
  return 0;
}
