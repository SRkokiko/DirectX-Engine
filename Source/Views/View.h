#pragma once

#include "Modules/Module.h"

/**
 * @brief Base class for views: ImGui windows that can be closed with their X button.
 *
 * Pass `&open` to ImGui::Begin (or the window's p_open parameter). ModuleEditor polls isOpen() every frame
 * and destroys the view once it is closed; enabling it again from the menu creates a fresh, open instance.
 */
class View : public Module
{
public:

    bool isOpen() const override { return open; }

protected:
    // NOTE: we add this indirection and not the ToggleList entry's `enabled` directly because the entries live in a std::vector, so a pointer into them could dangle,
    // and this way a view doesn't depend on the list. ModuleEditor polls isOpen() and clears `enabled` itself (ToggleList::disableWhere).
    bool open = true;
};
