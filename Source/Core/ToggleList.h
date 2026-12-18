#pragma once

#include <functional>
#include <memory>
#include <vector>

class ModuleD3D12;

namespace ToggleListDetail
{
    /** @brief ModuleD3D12::flush(), out of line so this header doesn't need ModuleD3D12.h. */
    void flush(ModuleD3D12* d3d12);

    /** @brief ModuleD3D12::isFrameOpen(), out of line for the same reason. */
    bool isFrameOpen(const ModuleD3D12* d3d12);
}

/**
 * @brief A list of objects that can be switched on and off from an ImGui menu (the hub's exercises, the editor's views).
 *
 * Each entry has a factory, an `enabled` flag (flipped by the menu) and an instance. sync() reconciles the two:
 * it creates the instance of a newly enabled entry and destroys the instance of a disabled one. Call it between
 * frames, never while the frame's command list is open.
 *
 * T may have `bool init()` (called after creation; false destroys it again) and `bool cleanUp()` (called before
 * destruction); types without them just use their constructor and destructor.
 */
template <typename T>
class ToggleList
{
public:

    /** @param d3d12 Flushed before an instance is destroyed, since the GPU may still be using its resources. */
    explicit ToggleList(ModuleD3D12* d3d12) : d3d12(d3d12)
    {
        assert(d3d12);
    }

    /** @brief Registers an entry; the list order is the order of the menu items and of forEach(). */
    void add(const char* name, std::function<std::unique_ptr<T>()> create, bool enabled = false)
    {
        entries.push_back({ name, std::move(create), enabled, nullptr });
    }

    /** @brief Creates/destroys instances to match each entry's `enabled` flag. */
    void sync()
    {
        assert(!ToggleListDetail::isFrameOpen(d3d12) && "ToggleList::sync() while the frame's command list is open");

        for (Entry& entry : entries)
        {
            if (entry.enabled && !entry.instance)
            {
                entry.instance = entry.create();
                if (!init(*entry.instance))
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

    /** @brief Builds a menu with a check mark item per entry; must be called inside an ImGui main menu bar. */
    void drawMenu(const char* title)
    {
        if (ImGui::BeginMenu(title))
        {
            // MenuItem flips entry.enabled itself when clicked; sync() acts on it next update()
            for (Entry& entry : entries)
                ImGui::MenuItem(entry.name, nullptr, &entry.enabled);
            ImGui::EndMenu();
        }
    }

    /** @brief Disables (so the next sync() destroys) every live instance for which `pred` returns true. */
    void disableWhere(const std::function<bool(const T&)>& pred)
    {
        for (Entry& entry : entries)
        {
            if (entry.instance && pred(*entry.instance))
                entry.enabled = false;
        }
    }

    /** @brief Calls `fn` on every live instance, in registration order. */
    void forEach(const std::function<void(T&)>& fn)
    {
        for (Entry& entry : entries)
            if (entry.instance)
                fn(*entry.instance);
    }

    /** @brief Waits for the GPU and destroys every live instance. */
    void destroyAll()
    {
        for (Entry& entry : entries)
            destroy(entry);
    }

private:
    struct Entry
    {
        const char* name;
        std::function<std::unique_ptr<T>()> create;
        bool enabled;
        std::unique_ptr<T> instance;
    };

    static bool init(T& instance)
    {
        if constexpr (requires { instance.init(); })
            return instance.init();
        else
            return true;
    }

    void destroy(Entry& entry)
    {
        if (!entry.instance)
            return;

        // The GPU may still be using the instance's PSO/buffers (frames in flight)
        ToggleListDetail::flush(d3d12);
        if constexpr (requires { entry.instance->cleanUp(); })
            entry.instance->cleanUp();
        entry.instance.reset();
    }

private:
    ModuleD3D12* d3d12 = nullptr;
    std::vector<Entry> entries;
};
