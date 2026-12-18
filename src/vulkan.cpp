#include "renderer/vulkan.hpp"
#include "renderer/command_buffers.hpp"
#include "renderer/command_pool.hpp"
#include "renderer/device.hpp"
#include "renderer/frame_buffers.hpp"
#include "renderer/instance.hpp"
#include "renderer/render_pass.hpp"
#include "renderer/swap_chain.hpp"
#include "renderer/sync_object.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

namespace Renderer
{
    namespace
    {
        template <typename T> const T& checked(const std::unique_ptr<T>& object)
        {
            if (!object)
                throw std::logic_error("[Vulkan] Init() wasn't called");
            return *object;
        }
    } // namespace

    Vulkan::Vulkan(GLFWwindow* window) : m_window { window }
    {}

    void Vulkan::Init()
    {
        m_instance =
            std::make_unique<Instance>(m_window, EnableValidationLayer);
        m_instance->Create();

        m_device = std::make_unique<Device>(*m_instance);
        m_device->Create();

        m_swapChain =
            std::make_unique<SwapChain>(m_window, *m_device, *m_instance);
        m_swapChain->Create();

        m_renderPass = std::make_unique<RenderPass>(*m_device, *m_swapChain);
        m_renderPass->Create();

        m_frameBuffers = std::make_unique<FrameBuffers>(
            FrameBuffersInit { .Device = *m_device,
                               .RenderPass = *m_renderPass,
                               .SwapChain = *m_swapChain });
        m_frameBuffers->Create();

        m_commandPool = std::make_unique<CommandPool>(*m_device);
        m_commandPool->Create();

        m_commandBuffers = std::make_unique<CommandBuffers>(*m_device);
        m_commandBuffers->Create(m_commandPool->Get(), MaxFramesInFlight);

        m_syncObjects.clear();
        for (uint32_t i = 0; i < MaxFramesInFlight; ++i) {
            auto syncObject = std::make_unique<SyncObject>(*m_device);
            syncObject->Create();
            m_syncObjects.emplace_back(std::move(syncObject));
        }
    }

    Vulkan::~Vulkan()
    {
        if (m_device)
            m_device->WaitIdle();

        m_syncObjects.clear();
        m_commandBuffers = nullptr;
        m_commandPool = nullptr;
        m_frameBuffers = nullptr;
        m_renderPass = nullptr;
        m_swapChain = nullptr;
        m_device = nullptr;
        m_instance = nullptr;
    }

    VkCommandBuffer Vulkan::BeginFrame(const VkClearColorValue& clearColor)
    {
        if (m_frameStarted)
            throw std::logic_error("[Vulkan] EndFrame() wasn't called");

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(m_window, &width, &height);
        if (width == 0 || height == 0)
            return VK_NULL_HANDLE;

        const VkExtent2D& extent = checked(m_swapChain).GetExtent();
        if (m_framebufferResized || std::cmp_not_equal(width, extent.width) ||
            std::cmp_not_equal(height, extent.height)) {
            if (!recreateSwapChain())
                return VK_NULL_HANDLE;
        }

        const SyncObject& syncObject = *m_syncObjects[m_currentFrame];
        syncObject.WaitForFence();

        const VkResult result = vkAcquireNextImageKHR(
            m_device->GetLogicalDevice(), m_swapChain->GetSwapChainKHR(),
            std::numeric_limits<uint64_t>::max(),
            syncObject.GetImageAvailableSemaphore(), VK_NULL_HANDLE,
            &m_imageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            recreateSwapChain();
            return VK_NULL_HANDLE;
        }
        if (result == VK_SUBOPTIMAL_KHR)
            m_framebufferResized = true;
        else if (result != VK_SUCCESS)
            throw std::runtime_error(
                "[Vulkan] Failed to acquire swap chain image");

        syncObject.ResetFence();
        m_commandBuffers->Reset(m_currentFrame);
        m_frameStarted = true;

        return m_commandBuffers->Begin(
            m_currentFrame,
            RenderPassBeginInfo { .FrameBuffer =
                                      m_frameBuffers->Get(m_imageIndex),
                                  .RenderPass = m_renderPass->Get(),
                                  .Extent = m_swapChain->GetExtent(),
                                  .ClearColor = clearColor });
    }

    void Vulkan::EndFrame()
    {
        if (!m_frameStarted)
            throw std::logic_error(
                "[Vulkan] BeginFrame() didn't start a frame");
        m_frameStarted = false;

        m_commandBuffers->End(m_currentFrame);
        m_commandBuffers->SubmitQueue(
            m_currentFrame, *m_syncObjects[m_currentFrame],
            m_swapChain->GetRenderFinishedSemaphore(m_imageIndex));

        const VkResult result = m_swapChain->PresentKHR(m_imageIndex);
        m_currentFrame = (m_currentFrame + 1) % MaxFramesInFlight;

        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR ||
            m_framebufferResized)
            recreateSwapChain();
        else if (result != VK_SUCCESS)
            throw std::runtime_error(
                "[Vulkan] Failed to present swap chain image");
    }

    bool Vulkan::recreateSwapChain()
    {
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(m_window, &width, &height);
        if (width == 0 || height == 0) {
            m_framebufferResized = true;
            return false;
        }

        m_device->WaitIdle();
        m_frameBuffers->Destroy();
        m_swapChain->Recreate();
        m_frameBuffers->Create();
        m_framebufferResized = false;
        return true;
    }

    void Vulkan::SetFramebufferResized()
    {
        m_framebufferResized = true;
    }

    void Vulkan::WaitIdle() const
    {
        if (m_device)
            m_device->WaitIdle();
    }

    bool Vulkan::IsValidationLayerEnabled() const
    {
        return m_instance ? m_instance->IsValidationLayerEnabled()
                          : EnableValidationLayer;
    }

    bool Vulkan::IsInitialized() const
    {
        return !m_syncObjects.empty();
    }

    const Instance& Vulkan::GetInstance() const
    {
        return checked(m_instance);
    }

    const Device& Vulkan::GetDevice() const
    {
        return checked(m_device);
    }

    const SwapChain& Vulkan::GetSwapChain() const
    {
        return checked(m_swapChain);
    }

    const RenderPass& Vulkan::GetRenderPass() const
    {
        return checked(m_renderPass);
    }

    VkExtent2D Vulkan::GetExtent() const
    {
        return checked(m_swapChain).GetExtent();
    }
} // namespace Renderer
