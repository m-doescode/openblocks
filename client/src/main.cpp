#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include "common.h"
#include "logger.h"
#include "objects/part/part.h"
#include "objects/service/cameracontroller.h"
#include "panic.h"
#include "physics/physics.h"
#include "scene/scene.h"
#include "version.h"

void errorCatcher(int id, const char* str);

int mode = 0;

void keyCallback(GLFWwindow* window, int key, int scancode, int action,
                 int mods);
void processInput(GLFWwindow* window);
void mouseCallback(GLFWwindow* window, double xpos, double ypos);
// void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void resizeCallback(GLFWwindow* window, int width, int height);

std::shared_ptr<BasePart> lastPart;

int main() {
    Logger::init();

    glfwSetErrorCallback(errorCatcher);

    std::string title = std::string() + "Openblocks Client " + BUILD_VERSION;

    glfwInit();
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(
                GLFW_OPENGL_PROFILE,
                GLFW_OPENGL_COMPAT_PROFILE); // Valid only in OpenGL 3.2+, see:
                                             // https://stackoverflow.com/a/70519392/16255372
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    GLFWwindow* window = glfwCreateWindow(1200, 900, title.c_str(), NULL, NULL);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetFramebufferSizeCallback(window, resizeCallback);

    glfwMakeContextCurrent(window);
    int version = gladLoadGL(glfwGetProcAddress);
    if (version == 0) {
        Logger::fatalError("Failed to initialize OpenGL context");
        panic();
    } else {
        Logger::debug("Initialized GL context version {}.{}",
                      GLAD_VERSION_MAJOR(version), GLAD_VERSION_MINOR(version));
    }

    physics::init();
    gDataModel->Init();
    scene::setup(1200, 900);

    // Baseplate
    gWorkspace()->AddChild(Part::New({
                .position = glm::vec3(0, -5, 0),
                .rotation = glm::vec3(0),
                .size = glm::vec3(512, 1.2, 512),
                .color = glm::vec3(0.388235, 0.372549, 0.384314),
                .anchored = true,
                .locked = true,
    }));

    gWorkspace()->AddChild(
                lastPart = Part::New({
                            .position = glm::vec3(0),
                            .rotation = glm::vec3(0),
                            .size = glm::vec3(4, 1.2, 2),
                            .color = glm::vec3(0.639216f, 0.635294f, 0.647059f),
                }));

    for (std::shared_ptr<Instance> inst : gWorkspace()->GetChildren()) {
        if (inst->GetType().className != "Part") continue;
        std::shared_ptr<BasePart> part =
                    std::dynamic_pointer_cast<BasePart>(inst);
        // TODO: (tgr) Physics refactor (sync)
        //         gWorkspace()->SyncPartPhysics(part);
    }

    float lastTime = glfwGetTime();
    do {
        float deltaTime = glfwGetTime() - lastTime;
        lastTime = glfwGetTime();

        processInput(window);
        gWorkspace()->PhysicsStep(deltaTime);
        scene::render(gDataModel);

        glfwSwapBuffers(window);
        glfwPollEvents();
    } while (!glfwWindowShouldClose(window));

    physics::deinit();
    scene::finish();
    glfwTerminate();
    return 0;
}

void errorCatcher(int id, const char* str) {
    Logger::fatalError("GLFW Error: [{}] {}", id, str);
}

float lastTime;
void processInput(GLFWwindow* window) {
    float deltaTime = glfwGetTime() - lastTime;
    lastTime = glfwGetTime();
    auto cameraController = gDataModel->GetService<CameraController>();

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraController->InputMovement(CameraController::Direction::FORWARD,
                                        deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraController->InputMovement(CameraController::Direction::BACKWARDS,
                                        deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraController->InputMovement(CameraController::Direction::LEFT,
                                        deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraController->InputMovement(CameraController::Direction::RIGHT,
                                        deltaTime);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        cameraController->InputMovement(CameraController::Direction::UP,
                                        deltaTime);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        cameraController->InputMovement(CameraController::Direction::DOWN,
                                        deltaTime);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        cameraController->InputMovement(CameraController::Direction::UP,
                                        deltaTime);
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        cameraController->InputMovement(CameraController::Direction::DOWN,
                                        deltaTime);

    if (mode == 2) {
        float shiftFactor =
                    (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
                                ? -0.5
                                : 0.5;
        shiftFactor *= deltaTime;
        if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
            // lastPart->rotation *= glm::angleAxis(shiftFactor, glm::vec3(1, 0,
            // 0));
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
        if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS) {
            // lastPart->rotation *= glm::angleAxis(shiftFactor, glm::vec3(0, 1,
            // 0));
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
        if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) {
            // lastPart->rotation *= glm::angleAxis(shiftFactor, glm::vec3(0, 0,
            // 1));
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
    }
}

bool mouseCapturing = false;
float lastX = 0, lastY = 0;
bool mouseFirst = true;
void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (!mouseCapturing) return;
    auto cameraController = gDataModel->GetService<CameraController>();

    if (mouseFirst) {
        lastX = xpos, lastY = ypos;
        mouseFirst = false;
    }

    float deltaX = xpos - lastX, deltaY = ypos - lastY;
    lastX = xpos, lastY = ypos;

    cameraController->InputRotation(deltaX, deltaY);
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_2) mouseCapturing = action == GLFW_PRESS;
    if (mouseCapturing) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    } else {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        mouseFirst = true;
    }
}

bool doDebugRender = false;
void keyCallback(GLFWwindow* window, int key, int scancode, int action,
                 int mods) {
    auto camera = gWorkspace()->GetCamera();
    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        gWorkspace()->AddChild(
                    lastPart = Part::New({
                                .position = camera->cframe.Position() +
                                            gWorkspace()->GetCamera()
                                                                    ->cframe
                                                                    .LookVector() *
                                                        glm::vec3(3),
                                .rotation = glm::vec3(0),
                                .size = glm::vec3(1, 1, 1),
                                .color = glm::vec3(1.0f, 0.5f, 0.31f),
                    }));
        // TODO: (tgr) Physics refactor (sync)
        //         gWorkspace()->SyncPartPhysics(lastPart);
    }

    float shiftFactor = (mods & GLFW_MOD_SHIFT) ? -0.2 : 0.2;
    if (mode == 0) {
        if (key == GLFW_KEY_X && action == GLFW_PRESS) {
            // lastPart->position.x += shiftFactor;
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
        if (key == GLFW_KEY_Y && action == GLFW_PRESS) {
            // lastPart->position.y += shiftFactor;
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
        if (key == GLFW_KEY_Z && action == GLFW_PRESS) {
            // lastPart->position.z += shiftFactor;
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
    } else if (mode == 1) {
        if (key == GLFW_KEY_X && action == GLFW_PRESS) {
            lastPart->size += Vector3(1, 0, 0) * shiftFactor;
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
        if (key == GLFW_KEY_Y && action == GLFW_PRESS) {
            lastPart->size += Vector3(0, 1, 0) * shiftFactor;
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
        if (key == GLFW_KEY_Z && action == GLFW_PRESS) {
            lastPart->size += Vector3(0, 0, 1) * shiftFactor;
            // TODO: (tgr) Physics refactor (sync)
            //             gWorkspace()->SyncPartPhysics(lastPart);
        }
    }

    if (key == GLFW_KEY_M && action == GLFW_PRESS) mode = 0;
    if (key == GLFW_KEY_E && action == GLFW_PRESS) mode = 1; // Enlarge
    if (key == GLFW_KEY_R && action == GLFW_PRESS) mode = 2;

    if (key == GLFW_KEY_LEFT_BRACKET && action == GLFW_PRESS)
        scene::setShowDebugStats(doDebugRender = !doDebugRender);
}

void resizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    scene::setViewport(width, height);
}