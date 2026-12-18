#pragma once

#include "Module.h"

#include <dxgi1_6.h>

/**
 * @brief Owns the D3D12 core: device, command queue, swap chain, render target views and the
 * per-frame command allocators, command list and fence.
 *
 * preRender() opens the frame and postRender() submits and presents it, so other modules only
 * record their draw commands in render() using getCommandList() and getCurrentRtvHandle().
 */
class ModuleD3D12 : public Module
{
public:

    /**
     * @param hWnd Window the swap chain presents to; its client area sets the back buffer size.
     */
    explicit ModuleD3D12(HWND hWnd);

    /**
     * @brief Creates the DXGI factory, adapter, device and command queue, then the swap chain, its
     * render target views and the per-frame command/fence resources.
     * @return false if any step fails (the failure is logged); the engine then shuts down.
     */
    bool init() override;

    /**
     * @brief Resizes the swap chain buffers to the new client area and rebuilds their RTVs.
     * Waits for the GPU to finish first, since the old buffers can't be released while in use.
     * Does nothing if the size didn't change or the swap chain doesn't exist yet.
     */
    void resize(UINT width, UINT height) override;

    /**
     * @brief Opens the frame: waits until the GPU has finished the last frame that used the current
     * back buffer, resets its command allocator and the command list, and records the
     * PRESENT -> RENDER_TARGET barrier. Other modules record their draw commands in render().
     */
    void preRender() override;

    /**
     * @brief Closes the frame: records the RENDER_TARGET -> PRESENT barrier, closes and submits the
     * command list, presents the back buffer and signals the fence so a later preRender()
     * knows when this frame's allocator can be reused.
     */
    void postRender() override;

    /**
     * @brief Releases every D3D12/DXGI object, after waiting for the GPU to finish pending work.
     * Safe to call after a partially failed init().
     */
    bool cleanUp() override;

    /**
     * @brief Command list of the frame being recorded.
     * @return Valid between preRender() and postRender(): the list is open for recording and
     * the current back buffer is in RENDER_TARGET state.
     */
    ID3D12GraphicsCommandList* getCommandList() const
    {
        assert(frameOpen && "getCommandList() is only valid between preRender() and postRender()");
        return commandList.Get();
    }

    /** @brief Whether a frame is being recorded: true between preRender() and postRender(). */
    bool isFrameOpen() const { return frameOpen; }

    /**
     * @brief RTV descriptor of the back buffer currently being drawn to.
     * @return Valid until the next Present.
     */
    D3D12_CPU_DESCRIPTOR_HANDLE getCurrentRtvHandle() const;

    /**
     * @brief DSV descriptor of the depth buffer (D32_FLOAT, same size as the back buffers).
     * @return Valid between init() and cleanUp(); the buffer stays in DEPTH_WRITE state and follows resize().
     * Modules that use it must bind it with OMSetRenderTargets, clear it every frame (depth 1.0) and
     * create their PSO with DSVFormat = DXGI_FORMAT_D32_FLOAT.
     */
    D3D12_CPU_DESCRIPTOR_HANDLE getDsvHandle() const;

    /**
     * @brief Current size of the back buffers, used to set the viewport and scissor.
     * @return Valid between init() and cleanUp(); follows resize().
     */
    void getBackBufferSize(UINT& width, UINT& height) const;

    /** @brief The D3D12 device.
     *  @return Owned by this module; valid between init() and cleanUp(). */
    ID3D12Device5* getDevice() const
    {
        assert(device && "getDevice() is only valid between init() and cleanUp()");
        return device.Get();
    }

    /** @brief The direct command queue.
     *  @return Owned by this module; valid between init() and cleanUp(). */
    ID3D12CommandQueue* getCommandQueue() const
    {
        assert(commandQueue && "getCommandQueue() is only valid between init() and cleanUp()");
        return commandQueue.Get();
    }

    /** @brief Blocks until the GPU has finished everything submitted to the queue so far. */
    void flush();

private:
    bool createSwapChain();
    bool createRenderTargets();
    bool createBackBufferViews();
    bool createDepthStencil();
    bool createDepthBuffer();
    bool createFrameResources();
    void waitForFence(UINT64 value);

private:
    HWND hWnd = nullptr;

    ComPtr<IDXGIFactory6> factory;
    ComPtr<IDXGIAdapter4> adapter;
    ComPtr<ID3D12Device5> device;

    ComPtr<ID3D12CommandQueue> commandQueue;
    ComPtr<IDXGISwapChain4> swapChain;

    // One RTV descriptor per back buffer: descriptor i <-> back buffer i
    static constexpr UINT BACK_BUFFER_COUNT = FRAMES_IN_FLIGHT;
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    ComPtr<ID3D12Resource> backBuffers[BACK_BUFFER_COUNT];
    UINT rtvDescriptorSize = 0;

    // Single depth buffer shared by all frames in flight (same as the back buffers' size)
    ComPtr<ID3D12DescriptorHeap> dsvHeap;
    ComPtr<ID3D12Resource> depthStencilBuffer;

    // One allocator per back buffer
    ComPtr<ID3D12CommandAllocator> commandAllocators[BACK_BUFFER_COUNT];
    ComPtr<ID3D12GraphicsCommandList> commandList;

    // The queue signals fenceCounter after each frame; frameFenceValues[i] is the value that
    // tells us the GPU finished the last frame that used back buffer i
    ComPtr<ID3D12Fence> fence;
    HANDLE fenceEvent = nullptr;
    UINT64 fenceCounter = 0;
    UINT64 frameFenceValues[BACK_BUFFER_COUNT] = {};

    bool frameOpen = false;     // Between preRender() and postRender(): the command list is open for recording
};
