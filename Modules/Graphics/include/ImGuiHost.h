#pragma once

#ifdef IMGUI_ENABLED
#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#endif
#include <GLFW/glfw3.h>

struct ImGuiContext;

namespace Graphics
{
    class ImGuiHost
    {
        ImGuiContext *imguiContext = nullptr;
        GLFWwindow *window = nullptr;
        bool imguiGlfwInitialized = false,
            imguiOpenGLInitialized = false;

        [[nodiscard]] bool IsInitialized() const noexcept
        {
            return imguiContext != nullptr && window != nullptr &&
                imguiGlfwInitialized && imguiOpenGLInitialized;
        }

    public:
        ImGuiHost() = default;
        ~ImGuiHost();
        ImGuiHost(const ImGuiHost &) = delete;
        ImGuiHost &operator=(const ImGuiHost &) = delete;

        bool Initialize(GLFWwindow &window);
        void Shutdown();
        [[nodiscard]] bool BeginFrame();
        [[nodiscard]] bool Render();
        [[nodiscard]] bool WantsKeyboardInput();
        [[nodiscard]] bool WantsMouseInput();
    };
}
#endif // IMGUI_ENABLED