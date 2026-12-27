#pragma once
#include "definitions/graphics.hpp" // IWYU pragma: keep

#include <functional>
#include <map>

struct controller {
    public:
        using KeyCallback = std::function<void(GLFWwindow*, int, int, int)>;

        controller() = default;
        controller(float x, float y, float zoom) : position({x, y}), zoom(zoom), targetZoom(zoom) {}

        void Update(GLFWwindow* window, double dt);

        void OnScroll(double x, double y);
        void OnMousePressRelease(GLFWwindow* w, int button, int action, int mods);
        void OnMouseDelta(GLFWwindow* w, double xpos, double ypos);

        glm::mat4 ViewMatrix() const;
        glm::mat4 ProjMatrix(float w, float h) const;

        void Register(int key, KeyCallback callback);
        void Handler(GLFWwindow* w, int key, int scancode, int action, int mods);

    private:
        std::map<int, KeyCallback> registry;

        glm::vec2 position = { 0.0f, 0.0f };
        double zoom = 1.0;
        double targetZoom = 1.0;
        double speed = 500.0;
        double zoomSpeed = 0.1;

        bool mousePressed = false;
        double xStart = 0.0;
        double yStart = 0.0;
};
