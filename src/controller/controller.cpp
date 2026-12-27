#include "controller.hpp"
#include <GLFW/glfw3.h>

void controller::Update(GLFWwindow* w, double dt) {
    const float zoomBlend = 1.0f - std::exp(-12.0f * dt);
    zoom = std::exp(std::log(zoom) + (std::log(targetZoom) - std::log(zoom)) * zoomBlend);

    double mult = 1.0;
    if (glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) mult *= 2.0;
    if (glfwGetKey(w, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) mult *= 5.0;

    const double step = speed * mult * dt / zoom;
    if (glfwGetKey(w, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(w, GLFW_KEY_UP) == GLFW_PRESS) position.y += step;
    if (glfwGetKey(w, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(w, GLFW_KEY_DOWN) == GLFW_PRESS) position.y -= step;
    if (glfwGetKey(w, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(w, GLFW_KEY_LEFT) == GLFW_PRESS) position.x -= step;
    if (glfwGetKey(w, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(w, GLFW_KEY_RIGHT) == GLFW_PRESS) position.x += step;
}

void controller::OnScroll(double x, double y) {
    targetZoom = glm::clamp(targetZoom * std::exp(y * zoomSpeed), 1e-9, 100.0);
}

void controller::OnMouseDelta(GLFWwindow* w, double xpos, double ypos) {
    if (!mousePressed) return;

    position.x -= (xpos - xStart) / zoom;
    position.y += (ypos - yStart) / zoom;
    glfwGetCursorPos(w, &xStart, &yStart);
}

void controller::OnMousePressRelease(GLFWwindow* w, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            mousePressed = true;
            glfwGetCursorPos(w, &xStart, &yStart);
        } else if (action == GLFW_RELEASE) {
            mousePressed = false;
        }
    }
}

glm::mat4 controller::ViewMatrix() const {
    glm::mat4 view = glm::mat4(1.0f);
    view = glm::scale(view, glm::vec3(zoom, zoom, 1.0f));
    view = glm::translate(view, glm::vec3(-position, 0.0f));
    return view;
}

glm::mat4 controller::ProjMatrix(float w, float h) const {
    auto p = glm::ortho(
        -w / 2.0f, w / 2.0f,
        -h / 2.0f, h / 2.0f,
        -1.0f, 1.0f
    );

    p[1][1] *= -1.0f;
    return p;
}

void controller::Register(int key, KeyCallback callback) {
    if (registry.contains(key)) {
        throw std::invalid_argument("attempted to set multiple callbacks for keycode " + std::to_string(key));
    }

    registry[key] = callback;
}

void controller::Handler(GLFWwindow* w, int key, int scancode, int action, int mods) {
    if (registry.contains(key)) {
        auto fn = registry.at(key);
        std::invoke(fn, w, scancode, action, mods);
    }
}
