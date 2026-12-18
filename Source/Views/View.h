#pragma once

#include "Core/FrameTime.h"

/**
 * @brief Base class for views: ImGui windows that can be closed with their X button.
 *
 * Not a Module: views are created and destroyed at runtime from the "Views" menu (ModuleEditor's ToggleList), so they
 * use their constructor and destructor instead of init()/cleanUp(), and get no resize or pre/post render calls.
 *
 * Pass `&open` to ImGui::Begin (or the window's p_open parameter). ModuleEditor polls isOpen() every frame
 * and destroys the view once it is closed; enabling it again from the menu creates a fresh, open instance.
 */
class View
{
public:

    virtual ~View() = default;

    /** @brief Called once per frame, before the ImGui frame starts; don't make ImGui calls here. */
    virtual void update(const FrameTime& time)
    {
    }

    /** @brief Builds the view's window; called from ModuleEditor::render(), inside the ImGui frame. */
    virtual void render() = 0;

    /** @brief Whether the view wants to stay alive; false once its X button was clicked. */
    bool isOpen() const { return open; }

protected:
    // NOTE: we add this indirection and not the ToggleList entry's `enabled` directly because the entries live in a std::vector, so a pointer into them could dangle,
    // and this way a view doesn't depend on the list. ModuleEditor polls isOpen() and clears `enabled` itself (ToggleList::disableWhere).
    bool open = true;
};
