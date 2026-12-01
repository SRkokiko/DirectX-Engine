#pragma once

#include <functional>
#include <memory>
#include <vector>

class Module;
class ModuleD3D12;

/**
 * @brief A list of modules that can be switched on and off from an ImGui menu (used for the exercises and the views).
 *
 * Each entry has a factory, an `enabled` flag (flipped by the menu) and an instance. sync() reconciles the two:
 * it creates the instance of a newly enabled entry and destroys the instance of a disabled one. Call it between
 * frames, never while the frame's command list is open.
 */
class ToggleList
{
public:

    /** @param d3d12 Flushed before an instance is destroyed, since the GPU may still be using its resources. */
    explicit ToggleList(ModuleD3D12* d3d12);

    /** @brief Registers an entry; the list order is the order of the menu items and of forEach(). */
    void add(const char* name, std::function<std::unique_ptr<Module>()> create, bool enabled = false);

    /** @brief Creates/destroys instances to match each entry's `enabled` flag. */
    void sync();

    /** @brief Builds a menu with a check mark item per entry; must be called inside an ImGui main menu bar. */
    void drawMenu(const char* title);

    /** @brief Disables (so the next sync() destroys) every live instance for which `pred` returns true. */
    void disableWhere(const std::function<bool(const Module&)>& pred);

    /** @brief Calls `fn` on every live instance, in registration order. */
    void forEach(const std::function<void(Module&)>& fn);

    /** @brief Waits for the GPU and destroys every live instance. */
    void destroyAll();

private:
    struct Entry
    {
        const char* name;
        std::function<std::unique_ptr<Module>()> create;
        bool enabled;
        std::unique_ptr<Module> instance;
    };

    void destroy(Entry& entry);

private:
    ModuleD3D12* d3d12 = nullptr;
    std::vector<Entry> entries;
};
