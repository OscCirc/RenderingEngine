#include "viewer.h"

#include "camera.h"
#include "model.h"
#include "renderer.h"
#include "scene.h"

#include "test_scene.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <filesystem>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>

namespace
{
struct ViewerInput
{
    Camera camera{glm::vec3(0.0f, 0.0f, 3.0f)};
    double lastX = 0.0;
    double lastY = 0.0;
    bool firstMouse = true;
};

void onMouseMove(GLFWwindow* window, double x, double y)
{
    auto& input = *static_cast<ViewerInput*>(glfwGetWindowUserPointer(window));
    if (input.firstMouse)
    {
        input.firstMouse = false;
    }
    else
    {
        const float dx = static_cast<float>(x - input.lastX);
        const float dy = static_cast<float>(input.lastY - y);
        input.camera.ProcessMouseMovement(dx, dy);
    }
    input.lastX = x;
    input.lastY = y;
}

void onScroll(GLFWwindow* window, double, double yOffset)
{
    auto& input = *static_cast<ViewerInput*>(glfwGetWindowUserPointer(window));
    input.camera.ProcessMouseScroll(static_cast<float>(yOffset));
}

void processInput(GLFWwindow* window, Camera& camera, float deltaTime)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
}

GLFWwindow* createViewerWindow(ViewerInput& input)
{
    if (!glfwInit()) throw std::runtime_error("Failed to initialize GLFW");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);

    GLFWwindow* window = glfwCreateWindow(800, 600, "LearnOpenGL", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(window);
    glfwSetWindowUserPointer(window, &input);
    glfwSetCursorPosCallback(window, onMouseMove);
    glfwSetScrollCallback(window, onScroll);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    return window;
}

void runViewerLoop(GLFWwindow* window, const std::string& modelPath, Camera& camera)
{
    const std::filesystem::path root(OPENGL_PRACTICE_SOURCE_DIR);
    Renderer renderer(root / "shader");
    Scene scene;

    Model& model = scene.LoadModel(modelPath);
    Model& mirrorModel = scene.LoadModel(modelPath);
    for (Mesh& mesh : mirrorModel.meshes)
        mesh.reflectivity = 1.0f;

    
    const glm::mat4 left = glm::translate(
        glm::mat4(1.0f), glm::vec3(-1.1f, 0.0f, -1.5f));
    const glm::mat4 right = glm::translate(
        glm::mat4(1.0f), glm::vec3(1.1f, 0.0f, -1.5f));
    scene.instances.push_back({std::cref(model), left, true});
    scene.instances.push_back({ std::cref(mirrorModel), right, false });

    // Test
    Add_glass(scene);
    Add_grass(scene);
    Add_Sky(scene);

    glfwSwapInterval(1);
    double lastFrame = glfwGetTime();
    while (!glfwWindowShouldClose(window))
    {
        const double now = glfwGetTime();
        const float deltaTime = static_cast<float>(now - lastFrame);
        lastFrame = now;
        processInput(window, camera, deltaTime);
        glfwPollEvents();

        int width = 0, height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) continue;

        renderer.render(scene, camera, width, height);
        glfwSwapBuffers(window);
    }
}
}

void runModelViewer(const std::string& modelPath)
{
    ViewerInput input;
    const auto closeWindow = [](GLFWwindow* window) {
        glfwDestroyWindow(window);
        glfwTerminate();
    };
    std::unique_ptr<GLFWwindow, decltype(closeWindow)> window(createViewerWindow(input), closeWindow);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        throw std::runtime_error("Failed to initialize GLAD");

    runViewerLoop(window.get(), modelPath, input.camera);
}
