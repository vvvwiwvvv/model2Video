#include <SFML/Graphics/Image.hpp>
#include <SFML/Window.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Window/Window.hpp>
#include <SFML/Window/WindowEnums.hpp>
#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/mesh.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <cstddef>
#include <fstream>
#include <functional>
#include <glad/glad.h>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
// function for creating shader program
GLuint createShaderProgram(const std::string &vertexShaderPath,
                           const std::string &fragmentShaderPath) {
  std::stringstream ss{};
  std::string vertexShaderSource{};
  std::string fragmentShaderSource{};
  std::ifstream file{vertexShaderPath};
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
  glShaderSource(vertexShader,   // shader
                 1,              // number of strings
                 &cVertexSource, // strings
                 nullptr);       // length of strings (nullptr for 1)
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

// struct for each vertex for the obj loader
struct Vertex {
  glm::vec3 Position;
  glm::vec3 Normal;
  glm::vec2 TexCoords;
};

template <typename... temp> bool ask(std::string prompt, temp &...target) {
  std::cout << prompt;
  std::string line;
  if (!std::getline(std::cin, line)) {
    return false;
  }
  std::istringstream ss(line);
  if (line.empty())
    return false;
  ((ss >> target), ...);
  return true;
}

// main
int main() {
  // window setup
  sf::ContextSettings settings{.depthBits = 24,
                               .stencilBits = 8,
                               .antiAliasingLevel = 4,
                               .majorVersion = 4,
                               .minorVersion = 6,
                               .attributeFlags = sf::ContextSettings::Core};
  sf::Window window(sf::VideoMode({800, 800}), "3D renderer",
                    sf::Style::Default, sf::State::Windowed, settings);
  window.setVerticalSyncEnabled(true);
  // vars
  bool running = true;
  static sf::Clock clock;
  auto size = window.getSize();
  float aspect = static_cast<float>(size.x) / static_cast<float>(size.y);
  auto axis = glm::vec3(0.5f, 0.7f, 0.3f);
  float speed = 2;
  auto location = glm::vec3(0.0f, 0.0f, 3.0f);
  auto fov = 45.0f;
  auto lightdir = glm::vec3(0.5, 1.0, 0.8);
  auto basecol = glm::vec3(0.2, 0.6, 1.0);
  auto bgCol = glm::vec3(0.2f, 0.2f, 0.3f);

  std::string name = "okuu.glb";

  // input params

  ask("Model name [eg: okuu.glb]: ", name);
  ask("Speed [eg: 2.0]: ", speed);
  ask("FOV [eg: 45]: ", fov);
  ask("Axis offset [eg: 0.5 0.7 0.3]: ", axis.x, axis.y, axis.z);
  ask("View offset [eg: 0.0 0.0 3.0]: ", location.x, location.y, location.z);
  ask("Base colour [eg: 0.2 0.6 1.0]: ", basecol.x, basecol.y, basecol.z);
  ask("Light direction [eg: 0.5 1.0 0.8]: ", lightdir.x, lightdir.y,
      lightdir.z);
  ask("Background Colour [eg: 0.0 0.0 0.0]: ", bgCol.x, bgCol.y, bgCol.z);
  // opengl setup
  if (!gladLoadGL()) {
    std::cerr << "Failed to initialize GLAD\n";
    return -1;
  }
  std::cout << "opengl " << glGetString(GL_VERSION) << '\n';
  glEnable(GL_DEPTH_TEST);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  GLuint program =
      createShaderProgram("assets/vertex.glsl", "assets/fragment.glsl");
  if (program == 0) {
    std::cerr << "shaders not found\n";
    return -1;
  }

  // 3d model loader w assimp
  Assimp::Importer importer;
  const aiScene *object = importer.ReadFile(
      "assets/in/" + name, aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                               aiProcess_JoinIdenticalVertices);

  std::unordered_map<unsigned int, glm::mat4> meshTransforms;
  std::function<void(const aiNode *, const glm::mat4 &)> walk =
      [&](const aiNode *node, const glm::mat4 &parent) {
        glm::mat4 local =
            glm::transpose(glm::make_mat4(&node->mTransformation.a1));
        glm::mat4 world = parent * local;
        for (unsigned int i = 0; i < node->mNumMeshes; ++i)
          meshTransforms[node->mMeshes[i]] = world;
        for (unsigned int i = 0; i < node->mNumChildren; ++i)
          walk(node->mChildren[i], world);
      };
  walk(object->mRootNode, glm::mat4(1.0f));
  std::vector<Vertex> vertices;
  std::vector<int> index;
  glm::vec3 bmin(FLT_MAX);
  glm::vec3 bmax(-FLT_MAX);

  for (int m = 0; m < object->mNumMeshes; m++) {
    const aiMesh *mesh = object->mMeshes[m];
    int base = static_cast<unsigned int>(vertices.size());
    glm::mat4 xform =
        meshTransforms.count(m) ? meshTransforms[m] : glm::mat4(1.0f);
    glm::mat3 nrmMat = glm::inverseTranspose(glm::mat3(xform));
    for (int i = 0; i < mesh->mNumVertices; i++) {

      Vertex vert;
      glm::vec3 pos = {mesh->mVertices[i].x, mesh->mVertices[i].y,
                       mesh->mVertices[i].z};
      vert.Position = glm::vec3(xform * glm::vec4(pos, 1.0f));
      bmin = glm::min(bmin, vert.Position);
      bmax = glm::max(bmax, vert.Position);
      vert.Normal = mesh->mNormals
                        ? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y,
                                    mesh->mNormals[i].z)
                        : glm::vec3(0.0f, 1.0f, 0.0f);

      vert.TexCoords = mesh->mTextureCoords[0]
                           ? glm::vec2(mesh->mTextureCoords[0][i].x,
                                       mesh->mTextureCoords[0][i].y)
                           : glm::vec2(0.0f);

      vertices.push_back(vert);
    }

    for (int i = 0; i < mesh->mNumFaces; i++) { // adds all indices to index
      aiFace face = mesh->mFaces[i];
      for (int j = 0; j < face.mNumIndices; j++) {
        index.push_back(base + face.mIndices[j]);
      }
    }
  }

  GLuint textureID = 0;
  aiMaterial *texMaterial =
      object->mMaterials[object->mMeshes[0]->mMaterialIndex]; // not entirely
                                                              // suree what this
                                                              // does ngl
  aiString texPath;                                           // :robot:
  if (texMaterial->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) ==
      AI_SUCCESS) {
    std::string texturePath = texPath.C_Str(); // convert to c string
    sf::Image img;
    bool valid;
    if (!texturePath.empty() and texturePath[0] == '*') {
      auto *t = object->mTextures[std::stoi(texturePath.substr(1))];
      valid = img.loadFromMemory(t->pcData, t->mWidth);
    } else {
      valid = img.loadFromFile("assets/in/" + texturePath);
    }
    if (valid) {
      img.flipVertically();
      glGenTextures(1, &textureID);
      glBindTexture(GL_TEXTURE_2D, textureID);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.getSize().x, img.getSize().y,
                   0, GL_RGBA, GL_UNSIGNED_BYTE, img.getPixelsPtr());
      glGenerateMipmap(GL_TEXTURE_2D);
    }
  }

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
  if (textureID != 0) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
  }
  glUniform1i(glGetUniformLocation(program, "textureSampler"), 0);
  glUniform1i(glGetUniformLocation(program, "hasTexture"),
              textureID != 0); // NEW
  GLuint modelLoc = glGetUniformLocation(program, "model");
  GLuint mvpLoc = glGetUniformLocation(program, "mvp");

  // mian loop
  while (running) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>())
        running = false;
    }
    glClearColor(bgCol.r, bgCol.g, bgCol.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    float angle = clock.getElapsedTime().asSeconds() * speed;

    glm::mat4 model = glm::rotate(glm::mat4(1.0f), angle, axis) *
                      glm::scale(glm::mat4(1.0f), glm::vec3(scaleAmount)) *
                      glm::translate(glm::mat4(1.0f), -center);
    glm::mat4 view = glm::lookAt(location, glm::vec3(0.0f, 0.0f, 0.0f),
                                 glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 proj = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
    glm::mat4 mvp = proj * view * model;
    glUseProgram(program);
    glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(mvp));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

    glBindVertexArray(vao);

    glDrawElements(GL_TRIANGLES, index.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    window.display();
  }
  glDeleteVertexArrays(1, &vao);
  glDeleteBuffers(1, &vbo);
  glDeleteProgram(program);
  return 0;
}
