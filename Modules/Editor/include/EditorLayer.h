#pragma once

// Engine
#include "Application.h"
#include "ECS.h"
#include "InputHandler.h"

// Graphics
#include "ImGuiHost.h"
#include "WindowHost.h"

#include "EditorWindows.h"

namespace Editor
{
    class EditorLayer : public Application::Layer
    {
    public:
        EditorLayer(Application &app);

        Int32 OnStart() override;
        Int32 OnTick(const Application::Time &time) override;
        void OnStop(const Int32 exitCode) override;

        ~EditorLayer();

    private:
        Graphics::WindowHost windowHost;
        Engine::InputHandler inputHandler;
        Graphics::ImGuiHost imguiHost;
        LogWindow logWindow;
        EntityInspectorWindow entityInspectorWindow;

        void BindInput();

        Engine::ECS::Archetypes::World world;

        Int32 DrawGUI();
    };

} // namespace Editor