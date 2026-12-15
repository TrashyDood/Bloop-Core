#pragma once

#ifdef IMGUI_ENABLED
#include "ECS.h"
#include "LogHandler.h"

#include <vector>

namespace Editor
{
    void BeginDockspace();

    class LogWindow
    {
        enum class LogLevelFilter
        {
            All,
            Info,
            Warning,
            Error
        };

        LogLevelFilter logLevelFilter = LogLevelFilter::All;
        bool autoScroll = true,
            showDate = false,
            showTime = false,
            showDepth = false,
            showThread = true;

    public:
        void Draw(LogHandler *logHandler = nullptr);
    };

    class EntityInspectorWindow
    {
    public:
        void Draw(const Engine::ECS::Archetypes::World &world,
            const std::vector<Engine::ECS::Archetypes::EntityHandle> &entities);
    };
}
#endif // IMGUI_ENABLED
