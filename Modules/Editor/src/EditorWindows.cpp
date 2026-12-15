#ifdef IMGUI_ENABLED
#include "EditorWindows.h"

#include <imgui.h>

#include <sstream>

void Editor::BeginDockspace()
{
    ImGui::DockSpaceOverViewport();
}

void Editor::LogWindow::Draw(LogHandler *logHandler)
{
    if (logHandler == nullptr)
        logHandler = &StaticLogHandler();

    if (!ImGui::Begin("Log"))
    {
        ImGui::End();
        return;
    }

    if (ImGui::Button("Clear"))
        logHandler->ClearLogEntries();
    ImGui::SameLine();
    const char *filterLabel = "All";
    switch (logLevelFilter)
    {
        case LogLevelFilter::Info: filterLabel = "Info"; break;
        case LogLevelFilter::Warning: filterLabel = "Warnings"; break;
        case LogLevelFilter::Error: filterLabel = "Errors"; break;
        case LogLevelFilter::All: break;
    }
    ImGui::SetNextItemWidth(110.f);
    if (ImGui::BeginCombo("Filter", filterLabel))
    {
        if (ImGui::Selectable("All", logLevelFilter == LogLevelFilter::All))
            logLevelFilter = LogLevelFilter::All;
        if (ImGui::Selectable("Info", logLevelFilter == LogLevelFilter::Info))
            logLevelFilter = LogLevelFilter::Info;
        if (ImGui::Selectable("Warnings", logLevelFilter == LogLevelFilter::Warning))
            logLevelFilter = LogLevelFilter::Warning;
        if (ImGui::Selectable("Errors", logLevelFilter == LogLevelFilter::Error))
            logLevelFilter = LogLevelFilter::Error;
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &autoScroll);
    ImGui::SameLine();
    ImGui::Checkbox("Date", &showDate);
    ImGui::SameLine();
    ImGui::Checkbox("Time", &showTime);
    ImGui::SameLine();
    ImGui::Checkbox("Depth", &showDepth);
    ImGui::SameLine();
    ImGui::Checkbox("Thread", &showThread);
    ImGui::Separator();

    const auto getTimestampText = [&](const std::string &timestamp)
    {
        if (!showDate && !showTime)
            return std::string{};

        const std::size_t separator = timestamp.find(' ');
        if (separator == std::string::npos || (showDate && showTime))
            return timestamp;

        return showDate ? timestamp.substr(0, separator) : timestamp.substr(separator + 1);
    };

    if (ImGui::BeginChild("LogEntries", ImVec2(0.f, 0.f), ImGuiChildFlags_Borders))
    {
        const bool wasAtBottom = ImGui::GetScrollY() >= ImGui::GetScrollMaxY();
        const std::vector<LogHandler::LogEntry> entries = logHandler->GetLogEntries();
        if (entries.empty())
            ImGui::TextDisabled("No log entries.");

        std::size_t visibleEntryCount = 0;
        for (std::size_t i = 0; i < entries.size(); ++i)
        {
            const LogHandler::LogEntry &entry = entries[i];
            if ((logLevelFilter == LogLevelFilter::Info && entry.level != LogHandler::Info) ||
                (logLevelFilter == LogLevelFilter::Warning && entry.level != LogHandler::Warning) ||
                (logLevelFilter == LogLevelFilter::Error && entry.level != LogHandler::Error))
                continue;

            ++visibleEntryCount;
            ImGui::PushID(static_cast<int>(i));
            
            if (showDepth)
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                    static_cast<float>(entry.depth) * ImGui::GetStyle().IndentSpacing);

            const char *levelName = "UNKNOWN";
            ImVec4 levelColor{0.8f, 0.8f, 0.8f, 1.f};
            switch (entry.level)
            {
                case LogHandler::Warning:
                    levelName = "WARNING";
                    levelColor = {1.f, 0.75f, 0.2f, 1.f};
                    break;
                case LogHandler::Info:
                    levelName = "INFO";
                    levelColor = {0.6f, 0.8f, 1.f, 1.f};
                    break;
                case LogHandler::Error:
                    levelName = "ERROR";
                    levelColor = {1.f, 0.35f, 0.35f, 1.f};
                    break;
            }

            ImGui::PushStyleColor(ImGuiCol_Text, levelColor);
            const std::string timestampText = getTimestampText(entry.timestampText);
            std::string prefix = "[" + std::to_string(i + 1);

            if (showDepth)
                prefix += "-" + std::to_string(static_cast<unsigned int>(entry.depth));

            prefix += "] ";
            if (!timestampText.empty())
                prefix += "[" + timestampText + "] ";

            prefix += "[" + std::string(levelName) + "]";
            if (entry.priority >= 1)
                prefix += " [P" + std::to_string(static_cast<unsigned int>(entry.priority)) + "]";

            if (showThread)
            {
                std::ostringstream threadId;
                threadId << entry.threadId;
                prefix += " [thread " + threadId.str() + "]";
            }
            prefix += " ";

            ImGui::TextWrapped("%s%s", prefix.c_str(), entry.message.c_str());
            ImGui::PopStyleColor();
            ImGui::PopID();
        }

        if (!entries.empty() && visibleEntryCount == 0)
            ImGui::TextDisabled("No log entries match this filter.");

        if (autoScroll && wasAtBottom)
            ImGui::SetScrollHereY(1.f);
    }

    ImGui::EndChild();
    ImGui::End();
}

void Editor::EntityInspectorWindow::Draw(
    const Engine::ECS::Archetypes::World &world,
    const std::vector<Engine::ECS::Archetypes::EntityHandle> &entities)
{
    using namespace Engine::ECS::Archetypes;

    if (!ImGui::Begin("Entities"))
    {
        ImGui::End();
        return;
    }

    ImGui::Text("%zu alive entities", entities.size());
    ImGui::Separator();
    if (ImGui::BeginChild("EntityList", ImVec2(0.f, 0.f), ImGuiChildFlags_Borders))
    {
        for (const EntityHandle &entity : entities)
        {
            if (!world.IsAlive(entity))
                continue;

            const auto componentIds = world.GetComponentIds(entity);
            if (!componentIds)
                continue;

            const std::string entityLabel =
                "Entity " + std::to_string(entity.index) + ":" + std::to_string(entity.generation);
            if (ImGui::TreeNode(entityLabel.c_str()))
            {
                if (componentIds->empty())
                    ImGui::TextDisabled("No components");
                else
                    for (const std::size_t componentId : *componentIds)
                    {
                        if (!ComponentRegistry::ValidId(componentId))
                        {
                            ImGui::Text("Component ID %zu (metadata unavailable)", componentId);
                            continue;
                        }

                        const ComponentInfo &info = ComponentRegistry::GetComponentInfo(componentId);
                        ImGui::BulletText("ID %zu | size %zu B | alignment %zu B",
                            componentId, info.size, info.alignment);
                    }
                ImGui::TreePop();
            }
        }
    }
    ImGui::EndChild();
    ImGui::End();
}
#endif // IMGUI_ENABLED
