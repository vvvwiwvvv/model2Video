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
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <glad/glad.h>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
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

// struct for each vertex for the glb loader
struct Vertex {
  glm::vec3 Position;
  glm::vec3 Normal;
  glm::vec2 TexCoords;
};

// template function for defaults and asking user for params
template <typename... temp> bool ask(std::string prompt, temp &...target) {
  std::cout << prompt;
  std::string line;
  if (!std::getline(std::cin, line)) {
    return false;
  }
  std::istringstream ss(line);
  if (line.empty())
    return false;
  ((ss >> target), ...); // input to vars
  return true;
}

// main
int main() {
  // vars
  bool running = true;
  static sf::Clock clock;
  auto axis = glm::vec3(0.5f, 0.7f, 0.3f);
  float speed = 2.0f;
  auto location = glm::vec3(0.0f, 0.0f, 3.0f);
  auto fov = 45.0f;
  auto lightdir = glm::vec3(0.5, 1.0, 0.8);
  auto basecol = glm::vec3(0.2, 0.2, 0.9);
  auto bgCol = glm::vec3(0.0f, 0.0f, 0.0f);
  int width = 800;
  int height = 800;
  auto displacement = glm::vec3(0.0f, 0.0f, 0.0f);
  float maxDisplacement = 30.0;
  float minDisplacement = 0.6;
  std::string name = "okuu.glb";
  int trans = 0;
  int render = 1;

  // input params
  ask(".glb model name [eg: okuu.glb]: ", name);
  ask("Rotation speed [eg: 2.0]: ", speed);
  ask("Rotation axis [eg: 0.5 0.7 0.3]: ", axis.x, axis.y, axis.z);
  ask("FOV [eg: 45]: ", fov);
  ask("View offset [eg: 0.0 0.0 3.0]: ", location.x, location.y, location.z);
  ask("Displacement per frame [eg: 0.0 0.0 0.0]: ", displacement.x,
      displacement.y, displacement.z);
  ask("Base model colour [eg: 0.2 0.6 1.0]: ", basecol.x, basecol.y, basecol.z);
  ask("Light direction [eg: 0.5 1.0 0.8]: ", lightdir.x, lightdir.y,
      lightdir.z);
  ask("Background Colour [eg: 0.0 0.0 0.0]: ", bgCol.x, bgCol.y, bgCol.z);
  ask("Opaque bg? [eg: 0]: ", trans);
  ask("Window width [eg: 800]: ", width);
  ask("Window height [eg: 800]: ", height);
  ask("Max displacement [eg: 30.0]: ", maxDisplacement);
  ask("Minimum displacement [eg: 0.6]: ", minDisplacement);
  ask("Output gif? [eg: 1]: ", render);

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
  window.setVerticalSyncEnabled(true);
  auto size = window.getSize();
  float aspect = static_cast<float>(size.x) / static_cast<float>(size.y);

  // opengl setup
  if (!gladLoadGL()) {
    std::cerr << "Failed to initialize GLAD\n";
    return -1;
  }
  std::cout << "opengl " << glGetString(GL_VERSION) << '\n'; // test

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

  // so all meshes keep relative transform (idk how this works)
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
  std::vector<unsigned int> index;

  std::vector<int> meshIndex; // for multipole textures
  std::vector<unsigned> meshTexture;

  glm::vec3 bmin(FLT_MAX);
  glm::vec3 bmax(-FLT_MAX); // min and max sizes for scaling down
  std::vector<GLuint> materialTextures(object->mNumMaterials, 0);

  for (unsigned mi = 0; mi < object->mNumMaterials; mi++) {
    aiMaterial *mat = object->mMaterials[mi];
    aiString texPath;
    if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) !=
        AI_SUCCESS) { // if texture
      continue;
    }
    std::string texturePath = texPath.C_Str(); // convert c string
    sf::Image img;                             // use sfml image to add texture
    bool valid = false;
    if (!texturePath.empty() and texturePath[0] == '*') {
      auto *t = object->mTextures[std::stoi(texturePath.substr(1))];
      valid = img.loadFromMemory(t->pcData, t->mWidth);
    } else {
      valid = img.loadFromFile("assets/in/" + texturePath); // proably wont work
    }
    if (valid) {            // see if atleast one method worked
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

  // loop over meshes
  for (int m = 0; m < object->mNumMeshes; m++) {
    meshIndex.push_back((int)index.size());
    const aiMesh *mesh = object->mMeshes[m];
    int base = static_cast<unsigned int>(vertices.size());
    glm::mat4 xform =
        meshTransforms.count(m)
            ? meshTransforms[m]
            : glm::mat4(1.0f); // use transforms for relative positions
    glm::mat3 nrmMat = glm::inverseTranspose(glm::mat3(xform));

    // loop over vertices
    for (int i = 0; i < mesh->mNumVertices; i++) {
      Vertex vert;
      // apply transformations like position scale textreu coordinates etc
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
  }

  // get center and scale amounts for zoom and stuff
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

  GLuint modelLoc = glGetUniformLocation(program, "model");
  GLuint mvpLoc = glGetUniformLocation(program, "mvp");
  GLint hasTextureLoc = glGetUniformLocation(program, "hasTexture");
  clock.restart();
  bool closed = false;                                   // ffmpeg stream closed
  std::vector<unsigned char> pixels(width * height * 4); // pixels list
                                                         //
  //"""" is due to nvim wrapping
  //  ffmpreg
  std::string command =
      "ffmpeg -y -f rawvideo -pixel_format rgba -video_size " +
      std::to_string(width) + "x" + std::to_string(height) +
      " -framerate 60 -i - -vf "
      "\"vflip,fps=30,split[s0][s1];[s0]palettegen[p];[s1][p]paletteuse\" "
      "-loop 0 assets/out/" +
      name + ".gif";

  auto fpipe = popen(command.c_str(), "w");
  int fps = 60;
  int frame = 0;

  // mian loop
  while (running) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>())
        running = false;
    }
    // clear with bgcol
    glClearColor(bgCol.r, bgCol.g, bgCol.b, static_cast<float>(trans));
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // get time
    float timeelapsed = static_cast<float>(frame) / static_cast<float>(fps);

    float angle = timeelapsed * speed;

    // check if too close/far or perfect loop (angle = intial angle)
    // //todo make gif loop smoother for rotation
    if ((glm::length(displacement) * timeelapsed > maxDisplacement ||
         (glm::length(location + (displacement * timeelapsed)) <
          minDisplacement)) ||
        ((angle >= 2.0f * glm::pi<float>()) &&
         glm::length(displacement) == 0)) {
      // running = false;
      frame = 0;
      timeelapsed = 0.0f;
      angle = 0.0f;
      if (!closed and render == 1) {
        pclose(fpipe);
        closed = true;
      }
      clock.restart();
    }

    // rotation
    glm::mat4 model = glm::rotate(glm::mat4(1.0f), angle, axis) *
                      glm::scale(glm::mat4(1.0f), glm::vec3(scaleAmount)) *
                      glm::translate(glm::mat4(1.0f), -center);
    // dispalcement
    glm::mat4 view =
        glm::lookAt(location + (displacement * timeelapsed),
                    glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0));
    // fov
    glm::mat4 proj = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
    // transforamtion
    glm::mat4 mvp = proj * view * model;
    glUseProgram(program);
    glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(mvp));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

    glBindVertexArray(vao);
    // draw triangles
    //
    for (int m = 0; m < meshIndex.size(); m++) {
      int f = meshIndex[m];
      int l;
      if (m + 1 < meshIndex.size()) {
        l = meshIndex[m + 1];
      } else {
        l = index.size();
      }

      glBindTexture(GL_TEXTURE_2D, meshTexture[m]);
      glUniform1i(hasTextureLoc, meshTexture[m] != 0);
      glDrawElements(GL_TRIANGLES, l - f, GL_UNSIGNED_INT,
                     (void *)(size_t)(f * 4));
    }
    glBindVertexArray(0);

    // write pixel data to ffmpeg (the goat)
    if (!closed and render == 1) {
      glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE,
                   pixels.data());
      fwrite(pixels.data(), 1, pixels.size(), fpipe);
    }
    window.display();
    frame++;
  }
  if (!closed) {
    pclose(fpipe);
  }

  glDeleteVertexArrays(1, &vao);
  glDeleteBuffers(1, &vbo);
  glDeleteProgram(program);
  return 0;
}
