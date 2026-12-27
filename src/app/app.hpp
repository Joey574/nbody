#pragma once
#include "simulation/simulation.hpp"
#include "renderer/renderer.hpp"
#include "cli/cli.hpp"

struct app {
    public:
    int Run(const cliargs& f);

    private:
    simulation sim;
    renderer   ren;

    static bool paused;

    int MainLoop(const cliargs& f);

    static inline void PrintPerfStats(bool isGpu, size_t frame, double sim_avg, double sim_last, double ren_avg, double ren_last, double fps);

    static void PauseCallback(GLFWwindow* w, int scancode, int action, int mods);
    static void ResetCallback(GLFWwindow* w, int scancode, int action, int mods);

};
