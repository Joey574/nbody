#include "app.hpp"
#include "controller/controller.hpp"

void app::PauseCallback(GLFWwindow* w, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        app::paused = !app::paused;
    }
}

void app::ResetCallback(GLFWwindow* w, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        Controller::instance().SetPosition(0.0f, 0.0f);
    }
}
