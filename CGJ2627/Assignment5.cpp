#include <cstddef> // IWYU pragma: keep
#include <memory>
#include "../mgl/mgl.hpp" // IWYU pragma: keep
#include "mesh-loader.hpp"
#include <vector>
#include <algorithm>
#include <cmath>
#include <glm/gtc/quaternion.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "../libraries/stb/stb_image.h"
#include <iostream>
#include "../mgl/mglTexture.hpp"

////////////////////////////////////////////////////////////////////////// SCENE NODE

class SceneNode {
public:
    mgl::Mesh* mesh = nullptr;
    mgl::ShaderProgram* shader = nullptr;

    GLuint texture = 0;
    GLuint normalTexture = 0;

    glm::mat4 modelMatrix = glm::mat4(1.0f);
    glm::vec4 color = glm::vec4(1.0f);

    float ka;       // Ambient coefficient
    float kd;       // Diffuse coefficient
    float ks;       // Specular coefficient
    float shininess;
    float reflectivity = 0.0f;

    SceneNode* parent = nullptr;
    std::vector<std::unique_ptr<SceneNode>> children;

    SceneNode* addChild(std::unique_ptr<SceneNode> child) {
        child->parent = this;
        SceneNode* node = child.get();
        children.push_back(std::move(child));
        return node;
    }

    void draw(const glm::mat4& parentMatrix, bool transparent) const {
        glm::mat4 finalMatrix = parentMatrix * modelMatrix;

        if (mesh != nullptr && shader != nullptr && (color.a < 1.0f) == transparent) {
            shader->bind();

            GLint matrixId = shader->Uniforms[mgl::MODEL_MATRIX].index;
            GLint colorId = shader->Uniforms["pieceColor"].index;

            glUniformMatrix4fv(matrixId, 1, GL_FALSE, glm::value_ptr(finalMatrix));
            glUniform4fv(colorId, 1, glm::value_ptr(color));
            glUniform1f(shader->Uniforms["ka"].index, ka);
            glUniform1f(shader->Uniforms["kd"].index, kd);
            glUniform1f(shader->Uniforms["ks"].index, ks);
            glUniform1f(shader->Uniforms["shininess"].index, shininess);
            glUniform1f(shader->Uniforms["reflectivity"].index, reflectivity);

            GLint useTextureId = shader->Uniforms["useTexture"].index;
            GLint textureId = shader->Uniforms["diffuseTexture"].index;

            glUniform1i(useTextureId, texture != 0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture);

            glUniform1i(textureId, 0);

            // Normal map
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, normalTexture);

            glUniform1i(shader->Uniforms["normalMap"].index, 2);
            glUniform1i(shader->Uniforms["useNormalMap"].index, normalTexture != 0);

            mesh->draw();
        }

        for (const auto& child : children)
            child->draw(finalMatrix, transparent);
    }
};

////////////////////////////////////////////////////////////////////////// CAMERAS

struct OrbitCamera {
  glm::vec3 center = glm::vec3(2.0f, 1.0f, 0.0f);
  glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
  float distance = 260.0f;
};

////////////////////////////////////////////////////////////////////////// MYAPP

class MyApp : public mgl::App {
public:
  void initCallback(GLFWwindow *win) override;
  void displayCallback(GLFWwindow *win, double elapsed) override;
  void windowCloseCallback(GLFWwindow *win) override;

private:
  const GLuint UBO_BP = 0;
  std::unique_ptr<mgl::ShaderProgram> Shaders = nullptr;
  std::unique_ptr<mgl::Camera> Camera = nullptr;
  std::vector<std::unique_ptr<mgl::Mesh>> Meshes;

  std::unique_ptr<SceneNode> Root;

  OrbitCamera Orbit;

  bool RightMousePressed = false;
  double PreviousMouseX = 0.0;
  double PreviousMouseY = 0.0;
  float MouseSensitivity = 0.005f;

  GLuint AppleTexture = 0;
  GLuint WoodTexture = 0;
  GLuint WoodNormalTexture = 0;

  std::unique_ptr<mgl::TextureCubeMap> CubeMap;

  void createTextures();

  // GLFW callbacks
  static MyApp* ActiveApp;

  static void mouseButtonCallback(GLFWwindow* win, int button, int action, int mods);
  static void cursorPositionCallback(GLFWwindow* win, double x, double y);
  static void scrollCallback(GLFWwindow* win, double xoffset, double yoffset);
  static void framebufferSizeCallback(GLFWwindow* win, int width, int height);

  void createShaderProgram();
  void drawScene();
  void createMeshes();
  void createSceneGraph();
};

MyApp* MyApp::ActiveApp = nullptr;

////////////////////////////////////////////////////////////////// meshes

void MyApp::createMeshes() {
    const std::string dir = "objects/";

    Meshes.push_back(MeshLoader::load(dir + "cabinet.obj"));
    Meshes.push_back(MeshLoader::load(dir + "door.obj"));
    Meshes.push_back(MeshLoader::load(dir + "glass.obj"));
    Meshes.push_back(MeshLoader::load(dir + "handle.obj"));
    Meshes.push_back(MeshLoader::load(dir + "Apple.obj"));
}

////////////////////////////////////////////////////////////////// scene graph

void MyApp::createSceneGraph() {
    Root = std::make_unique<SceneNode>();

    GLuint Textures[] = {
        WoodTexture,   // Cabinet
        WoodTexture,   // Door
        0,             // Glass
        0,             // Handle
        AppleTexture   // Apple
    };

    GLuint NormalTextures[] = {WoodNormalTexture, WoodNormalTexture, 0, 0, 0};

    const glm::vec4 Wood(0.5f, 0.3f, 0.15f, 1.0f);
    const glm::vec4 Glass(0.6f, 0.8f, 0.9f, 0.2f);
    const glm::vec4 Metal(0.8f, 0.7f, 0.3f, 1.0f);
    const glm::vec4 Apple(1.0f, 0.0f, 0.0f, 1.0f);

    const glm::vec4 Colors[] = {Wood, Wood, Glass, Metal, Apple};

    const float Ka[] = {0.2f, 0.2f, 0.2f, 0.15f, 0.2f};

    const float Kd[] = {0.8f, 0.8f, 0.7f, 0.15f, 0.8f};

    const float Ks[] = {0.1f, 0.1f, 0.5f, 0.90f, 0.0f};

    const float Shininess[] = {16.0f, 16.0f, 80.0f, 80.0f, 0.0f};

    for (size_t i = 0; i < Meshes.size(); i++) {
        auto object = std::make_unique<SceneNode>();

        object->mesh = Meshes[i].get();
        object->shader = Shaders.get();
        object->texture = Textures[i];
        object->normalTexture = NormalTextures[i];
        object->color = Colors[i];
        object->ka = Ka[i];
        object->kd = Kd[i];
        object->ks = Ks[i];
        object->shininess = Shininess[i];

        if (i == 3) {
            object->reflectivity = 0.9f; // Metallic handle
        }

        // Apple position
        if (i == 4) {
            object->modelMatrix = glm::translate(
                glm::mat4(1.0f),
                glm::vec3(1.6f, 0.15f, -0.5f)
            );

            object->modelMatrix = glm::rotate(
                object->modelMatrix,
                glm::radians(270.0f),
                glm::vec3(0.0f, 1.0f, 0.0f)
            );

            object->modelMatrix = glm::scale(
                object->modelMatrix,
                glm::vec3(0.75f)
            );
        }

        Root->addChild(std::move(object));
    }
}

///////////////////////////////////////////////////////////////////////// SHADER

void MyApp::createShaderProgram() {
  Shaders = std::make_unique<mgl::ShaderProgram>();
  Shaders->addShader(GL_VERTEX_SHADER, "cube-vs.glsl");
  Shaders->addShader(GL_FRAGMENT_SHADER, "cube-fs.glsl");

  Shaders->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
  Shaders->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);

  Shaders->addUniform(mgl::MODEL_MATRIX);
  Shaders->addUniform("pieceColor");
  Shaders->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);

  Shaders->addAttribute("inTexcoord", 3);

  Shaders->addAttribute("inTangent", mgl::Mesh::TANGENT);
  Shaders->addAttribute("inBitangent", mgl::Mesh::BITANGENT);

  Shaders->addUniform("diffuseTexture");
  Shaders->addUniform("useTexture");

  Shaders->addUniform("lightPos");
  Shaders->addUniform("lightColor");
  Shaders->addUniform("viewPos");
  Shaders->addUniform("ka");
  Shaders->addUniform("kd");
  Shaders->addUniform("ks");
  Shaders->addUniform("shininess");

  Shaders->addUniform("cubeMap");
  Shaders->addUniform("reflectivity");

  Shaders->addUniform("normalMap");
  Shaders->addUniform("useNormalMap");

  Shaders->create();
}

////////////////////////////////////////////////////////////////////////// SCENE

void MyApp::drawScene() {
  // calculate camera position
  glm::vec3 cameraPosition = Orbit.center + Orbit.rotation * glm::vec3(0.0f, 0.0f, Orbit.distance);

  // calculate camera up vector
  glm::vec3 cameraUp = Orbit.rotation * glm::vec3(0.0f, 1.0f, 0.0f);

  // calculate View Matrix
  glm::mat4 view = glm::lookAt(cameraPosition, Orbit.center, cameraUp);
  Camera->setViewMatrix(view);

  GLFWwindow* win = glfwGetCurrentContext();

  int width, height;
  glfwGetFramebufferSize(win, &width, &height);

  if (width <= 0 || height <= 0)
      return;

  float aspect = static_cast<float>(width) / height;

  glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 1000.0f);
  Camera->setProjectionMatrix(projection);

  // Light position
  glm::vec3 lightPos(15.0f, 8.0f, 10.0f);

  // White light
  glm::vec3 lightColor(1.0f, 1.0f, 1.0f);

  Shaders->bind();

  // Send light position
  glUniform3fv(Shaders->Uniforms["lightPos"].index, 1, glm::value_ptr(lightPos));

  // Send light color
  glUniform3fv(Shaders->Uniforms["lightColor"].index, 1, glm::value_ptr(lightColor));

  // Send camera position
  glUniform3fv(Shaders->Uniforms["viewPos"].index, 1, glm::value_ptr(cameraPosition));

  glActiveTexture(GL_TEXTURE1);
  CubeMap->bind();

  glUniform1i(Shaders->Uniforms["cubeMap"].index, 1);

  // Draw opaque objects
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);

  Root->draw(glm::mat4(1.0f), false);

  // Draw transparent objects
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(GL_FALSE);

  Root->draw(glm::mat4(1.0f), true);

  // Restore OpenGL state
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
}

////////////////////////////////////////////////////////////////////// CALLBACKS

void MyApp::initCallback(GLFWwindow *win) {
  createMeshes();
  createShaderProgram();
  createTextures();
  createSceneGraph();

  CubeMap = std::make_unique<mgl::TextureCubeMap>();
  CubeMap->loadCubeMap("Textures/Cubemap/", ".png");

  // Configure cubemap filtering
  glActiveTexture(GL_TEXTURE1);
  CubeMap->bind();

  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

  CubeMap->unbind();

  Camera = std::make_unique<mgl::Camera>(UBO_BP);

  // initialize camera
  glm::vec3 cameraInitialPosition(2.0f, 2.0f, 15.0f);
  glm::mat4 cameraInitialView = glm::lookAt(cameraInitialPosition, Orbit.center, glm::vec3(0.0f, 1.0f, 0.0f));
  Orbit.rotation = glm::normalize(glm::quat_cast(glm::inverse(cameraInitialView)));
  Orbit.distance = glm::length(cameraInitialPosition - Orbit.center);

  // register mouse callbacks
  ActiveApp = this;
  glfwSetMouseButtonCallback(win, mouseButtonCallback);
  glfwSetCursorPosCallback(win, cursorPositionCallback);
  glfwSetScrollCallback(win, scrollCallback);
  glfwSetFramebufferSizeCallback(win, framebufferSizeCallback);
}

void MyApp::displayCallback(GLFWwindow* win, double elapsed) {
    drawScene();
}

void MyApp::windowCloseCallback(GLFWwindow *win [[maybe_unused]]) {
  Root.reset();
  Meshes.clear();
  ActiveApp = nullptr;
  glDeleteTextures(1, &AppleTexture);
  glDeleteTextures(1, &WoodTexture);
  glDeleteTextures(1, &WoodNormalTexture);

  CubeMap.reset();
}

void MyApp::framebufferSizeCallback(GLFWwindow* win, int width, int height) {
    glViewport(0, 0, width, height);
}

void MyApp::mouseButtonCallback(GLFWwindow* win, int button, int action, int mods) {
    MyApp* app = ActiveApp;

    if (!app)
        return;

    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            app->RightMousePressed = true;
            glfwGetCursorPos(win, &app->PreviousMouseX, &app->PreviousMouseY);
        }
        else if (action == GLFW_RELEASE)
            app->RightMousePressed = false;
    }
}

void MyApp::cursorPositionCallback(GLFWwindow* win, double x, double y) {
    MyApp* app = ActiveApp;

    if (!app)
        return;

    if (app->RightMousePressed) {
        float deltaX = static_cast<float>(x - app->PreviousMouseX);
        float deltaY = static_cast<float>(y - app->PreviousMouseY);

        app->PreviousMouseX = x;
        app->PreviousMouseY = y;

        // horizontal rotation around world Z
        glm::quat yaw = glm::angleAxis(-deltaX * app->MouseSensitivity, glm::vec3(0.0f, 1.0f, 0.0f));

        // vertical rotation around camera local X
        glm::quat pitch = glm::angleAxis(-deltaY * app->MouseSensitivity, glm::vec3(1.0f, 0.0f, 0.0f));

        // update camera orientation
        app->Orbit.rotation = glm::normalize(yaw * app->Orbit.rotation * pitch);
    }
}

void MyApp::scrollCallback(GLFWwindow* win, double xoffset, double yoffset) {
  MyApp* app = ActiveApp;

  if (!app)
    return;

  OrbitCamera& camera = app->Orbit;

  camera.distance = camera.distance * std::pow(0.9f, static_cast<float>(yoffset));
  camera.distance = std::clamp(camera.distance, 0.5f, 20.0f);
}

////////////////////////////////////////////////////////////////////////// TEXTURES

GLuint loadTexture(const char* filename, bool pixelated = false) {
    GLuint texture;
    int width, height, channels;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(
        filename, &width, &height, &channels, 4
    );

    if (!data) {
        std::cerr << "Failed to load texture: " << filename << std::endl;
        return 0;
    }

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    if (pixelated) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    else {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }

    stbi_image_free(data);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

void MyApp::createTextures() {
    AppleTexture = loadTexture("Textures/Apple.png", true);
    WoodTexture = loadTexture("Textures/rosewood_veneer_02_diff_4k.jpg");

    WoodNormalTexture = loadTexture("Textures/rosewood_veneer_02_nor_gl_4k.png");
}
/////////////////////////////////////////////////////////////////////////// MAIN

int main() {
  mgl::Engine &engine = mgl::Engine::getInstance();
  engine.setApp(std::make_unique<MyApp>());
  engine.setOpenGL(4, 6);
  engine.setWindow(800, 600, "Hello Modern 3D World", 0, 1);
  engine.init();
  engine.run();
  return EXIT_SUCCESS;
}