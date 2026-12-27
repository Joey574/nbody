#pragma once
#include "definitions/graphics.hpp" // IWYU pragma: keep

#include <functional>
#include <map>

struct controller {
    using KeyCallback = std::function<void(GLFWwindow*, int, int, int)>;

    public:
        controller() = default;

        void Register(int key, KeyCallback callback);
        void Handler(GLFWwindow* w, int key, int scancode, int action, int mods);

    private:
        std::map<int, KeyCallback> registry;
};
