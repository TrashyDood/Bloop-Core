#ifdef IMGUI_ENABLED
#include "ImGuiHost.h"

#include "LogHandler.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

Graphics::ImGuiHost::~ImGuiHost()
{
    Shutdown();
}

bool Graphics::ImGuiHost::Initialize(GLFWwindow &targetWindow)
{
    if (IsInitialized() && window == &targetWindow)
        return true;

    if (imguiContext != nullptr || window != nullptr || imguiGlfwInitialized || imguiOpenGLInitialized)
        Shutdown();

    window = &targetWindow;
    glfwMakeContextCurrent(window);
    IMGUI_CHECKVERSION();
    if (!(imguiContext = ImGui::CreateContext()))
    {
        LOG_ERROR("Failed to create ImGui context.\n");
        window = nullptr;
        return false;
    }
    ImGui::SetCurrentContext(imguiContext);
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui::StyleColorsDark();
    ImGuiStyle &style = ImGui::GetStyle();
    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.18f, 0.18f, 0.18f, 1.f);
    style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.12f, 0.12f, 0.12f, 0.75f);

    if (!(imguiGlfwInitialized = ImGui_ImplGlfw_InitForOpenGL(window, true)))
    {
        LOG_ERROR("Failed to initialize ImGui GLFW backend.\n");
        Shutdown();
        return false;
    }

    if (!(imguiOpenGLInitialized = ImGui_ImplOpenGL3_Init("#version 330")))
    {
        LOG_ERROR("Failed to initialize ImGui OpenGL backend.\n");
        Shutdown();
        return false;
    }

    LOG_INFO("ImGui initialized.\n");
    return true;
}

void Graphics::ImGuiHost::Shutdown()
{
    if (imguiContext == nullptr && window == nullptr && !imguiGlfwInitialized && !imguiOpenGLInitialized)
        return;

    ImGuiContext *previousContext = ImGui::GetCurrentContext();
    ImGuiContext *contextBeingDestroyed = imguiContext;
    GLFWwindow *previousWindow = glfwGetCurrentContext();
    GLFWwindow *windowBeingDestroyed = window;
    if (imguiContext != nullptr)
    {
        if (window != nullptr)
            glfwMakeContextCurrent(window);
        ImGui::SetCurrentContext(imguiContext);
    }

    if (imguiOpenGLInitialized)
    {
        if (imguiContext != nullptr && ImGui::GetIO().BackendRendererUserData != nullptr)
            ImGui_ImplOpenGL3_Shutdown();
        else
            LOG_ERROR("ImGui OpenGL backend state is missing during shutdown.\n");
        imguiOpenGLInitialized = false;
    }

    if (imguiGlfwInitialized)
    {
        if (imguiContext != nullptr && ImGui::GetIO().BackendPlatformUserData != nullptr)
            ImGui_ImplGlfw_Shutdown();
        else
            LOG_ERROR("ImGui GLFW backend state is missing during shutdown.\n");
        imguiGlfwInitialized = false;
    }

    if (imguiContext != nullptr)
    {
        ImGui::DestroyContext(imguiContext);
        imguiContext = nullptr;
    }

    window = nullptr;
    ImGui::SetCurrentContext(previousContext == contextBeingDestroyed ? nullptr : previousContext);
    if (previousWindow != windowBeingDestroyed)
        glfwMakeContextCurrent(previousWindow);
}

bool Graphics::ImGuiHost::BeginFrame()
{
    if (!IsInitialized())
    {
        LOG_ERROR("Cannot begin an ImGui frame before the context is initialized.\n");
        return false;
    }

    glfwMakeContextCurrent(window);
    ImGui::SetCurrentContext(imguiContext);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    return true;
}

bool Graphics::ImGuiHost::Render()
{
    if (!IsInitialized())
    {
        LOG_ERROR("Cannot render an ImGui frame before the context is initialized.\n");
        return false;
    }

    glfwMakeContextCurrent(window);
    ImGui::SetCurrentContext(imguiContext);
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return true;
}

bool Graphics::ImGuiHost::WantsKeyboardInput()
{
    if (!IsInitialized())
        return false;

    ImGuiContext *previousContext = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(imguiContext);
    const bool wantsInput = ImGui::GetIO().WantCaptureKeyboard;
    ImGui::SetCurrentContext(previousContext);
    return wantsInput;
}

bool Graphics::ImGuiHost::WantsMouseInput()
{
    if (!IsInitialized())
        return false;

    ImGuiContext *previousContext = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(imguiContext);
    const bool wantsInput = ImGui::GetIO().WantCaptureMouse;
    ImGui::SetCurrentContext(previousContext);
    return wantsInput;
}
#endif // IMGUI_ENABLED