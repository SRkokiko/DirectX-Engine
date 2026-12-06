#include "Globals.h"
#include "ViewLog.h"

#include "Core/LogBuffer.h"

#include "imgui.h"

void ViewLog::render()
{
    // Default layout (FirstUseEver: a saved imgui.ini wins): bottom-right corner
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 10.0f, viewport->WorkPos.y + viewport->WorkSize.y - 10.0f), ImGuiCond_FirstUseEver, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(700.0f, 220.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Log", &open))
    {
        ImGui::End();
        return;
    }

    LogBuffer& log = LogBuffer::get();

    if (ImGui::Button("Clear"))
        log.clear();
    ImGui::SameLine();
    ImGui::Checkbox("Info", &showInfo);
    ImGui::SameLine();
    ImGui::Checkbox("Warnings", &showWarnings);
    ImGui::SameLine();
    ImGui::Checkbox("Errors", &showErrors);
    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &autoScroll);
    ImGui::SameLine();
    filter.Draw("Filter", 200.0f);

    ImGui::Separator();

    if (ImGui::BeginChild("##logScroll", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar))
    {
        log.read([this](const std::deque<LogBuffer::Entry>& entries)
        {
            for (const LogBuffer::Entry& entry : entries)
            {
                if ((entry.level == LogLevel::Info && !showInfo) ||
                    (entry.level == LogLevel::Warning && !showWarnings) ||
                    (entry.level == LogLevel::Error && !showErrors))
                    continue;

                if (!filter.PassFilter(entry.text.c_str()) && !filter.PassFilter(entry.file.c_str()))
                    continue;

                ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_Text);
                if (entry.level == LogLevel::Warning)
                    color = ImVec4(1.0f, 0.8f, 0.2f, 1.0f);
                else if (entry.level == LogLevel::Error)
                    color = ImVec4(1.0f, 0.35f, 0.35f, 1.0f);

                ImGui::PushStyleColor(ImGuiCol_Text, color);
                ImGui::Text("[%8.3f] %s(%d): %s", entry.timeSeconds, entry.file.c_str(), entry.line, entry.text.c_str());
                ImGui::PopStyleColor();
            }
        });

        // Only stick to the bottom while the user hasn't scrolled up
        if (autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
            ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();

    ImGui::End();
}
