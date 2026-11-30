#pragma once

#include "View.h"

/**
 * @brief View that shows the engine log (LogBuffer) with a text filter, per-level toggles and auto-scroll.
 */
class ViewLog : public View
{
public:

    /** @brief Builds the Log window; needs the ImGui frame ModuleEditor started in preRender(). */
    void render() override;

private:
    ImGuiTextFilter filter;
    bool showInfo = true;
    bool showWarnings = true;
    bool showErrors = true;
    bool autoScroll = true;
};
