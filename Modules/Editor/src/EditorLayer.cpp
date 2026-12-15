#include "EditorLayer.h"

#include <utility>

namespace Editor
{

    EditorLayer::EditorLayer(Application &app)
        : Application::Layer(app), windowHost(Graphics::WindowHost()) { }

    Int32 EditorLayer::OnStart()
    {
        using namespace Graphics;

        LOG_INFO("Starting editor layer...\n");

        Graphics::WindowHost::Config windowConfig{1920, 1080, "Bloop Core Engine", true};
        InputCallbacks inputCallbacks{[&](const Input::KeyCode key, const Input::KeyAction action)
            {
                if (!imguiHost.WantsKeyboardInput())
                    inputHandler.OnKeyStateChanged(key, action);
            },
            [&](const Input::MouseKeyCode button, const Input::KeyAction action)
            {
                if (!imguiHost.WantsMouseInput())
                    inputHandler.OnKeyStateChanged(button, action);
            }};

        if (!windowHost.Initialize(std::move(windowConfig), std::move(inputCallbacks)))
        {
            LOG_ERROR("Failed to initialize window for editor layer.\n");
            return EXIT_FAILURE;
        }

        if (!imguiHost.Initialize(windowHost.GetWindow()))
        {
            LOG_ERROR("Failed to initialize ImGui for editor layer.\n");
            return EXIT_FAILURE;
        }

        BindInput();

        return EXIT_SUCCESS;
    }

    Int32 EditorLayer::OnTick(const Application::Time &)
    {
        LOG_SCOPE;

        windowHost.PollEvents();
        if (windowHost.ShouldClose())
        {
            GetApplication().RequestStop();
            return EXIT_SUCCESS;
        }

        if (DrawGUI() != EXIT_SUCCESS)
        {
            GetApplication().RequestStop();
            return EXIT_FAILURE;
        }

        windowHost.PresentFrame();
        return EXIT_SUCCESS;
    }

    void EditorLayer::OnStop(const Int32 exitCode)
    {
        LOG_SCOPE;
        imguiHost.Shutdown();
        windowHost.Shutdown();
    }

    void EditorLayer::BindInput()
    {
        LOG_SCOPE;

        inputHandler.BindKey(
            [&](const Input::InputCode &key, const Input::KeyAction &action)
            {
                if (action != Input::KeyAction::Pressed)
                    return;

                GetApplication().RequestStop();
            },
            Input::KeyCode::Escape);

        LOG_INFO("Input bindings established for editor layer.\n");
    }

    Int32 EditorLayer::DrawGUI()
    {
        if (!windowHost.Bind())
            return EXIT_SUCCESS;

        if (!imguiHost.BeginFrame())
            return EXIT_FAILURE;

        BeginDockspace();
        const auto aliveEntities = world.GetAliveEntities();
        logWindow.Draw();
        entityInspectorWindow.Draw(world, aliveEntities);

        return imguiHost.Render() ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    EditorLayer::~EditorLayer()
    {
    }

} // namespace Editor