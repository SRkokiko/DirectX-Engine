#include "Globals.h"
#include "ToggleList.h"

#include "Modules/ModuleD3D12.h"

#include "imgui.h"

ToggleList::ToggleList(ModuleD3D12* d3d12) : d3d12(d3d12)
{
}

void ToggleList::add(const char* name, std::function<Module*()> create, bool enabled)
{
    entries.push_back({ name, std::move(create), enabled, nullptr });
}

// Reconciles each entry's `enabled` flag (set by the menu) with its `instance`
void ToggleList::sync()
{
    for (Entry& entry : entries)
    {
        if (entry.enabled && !entry.instance)
        {
            entry.instance = entry.create();
            if (!entry.instance->init())
            {
                LOG_ERROR("Failed to init '%s'", entry.name);
                destroy(entry);
                entry.enabled = false;
            }
            else
            {
                LOG("Created '%s'", entry.name);
            }
        }
        else if (!entry.enabled && entry.instance)
        {
            destroy(entry);
            LOG("Destroyed '%s'", entry.name);
        }
    }
}

void ToggleList::drawMenu(const char* title)
{
    if (ImGui::BeginMenu(title))
    {
        // MenuItem flips entry.enabled itself when clicked; sync() acts on it next update()
        for (Entry& entry : entries)
            ImGui::MenuItem(entry.name, nullptr, &entry.enabled);
        ImGui::EndMenu();
    }
}

void ToggleList::disableWhere(const std::function<bool(const Module&)>& pred)
{
    for (Entry& entry : entries)
    {
        if (entry.instance && pred(*entry.instance))
            entry.enabled = false;
    }
}

void ToggleList::forEach(const std::function<void(Module&)>& fn)
{
    for (Entry& entry : entries)
        if (entry.instance)
            fn(*entry.instance);
}

void ToggleList::destroyAll()
{
    for (Entry& entry : entries)
        destroy(entry);
}

void ToggleList::destroy(Entry& entry)
{
    if (!entry.instance)
        return;

    // The GPU may still be using the instance's PSO/buffers (frames in flight)
    d3d12->flush();
    entry.instance->cleanUp();
    delete entry.instance;
    entry.instance = nullptr;
}
