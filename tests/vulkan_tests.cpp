#include "vulkan_fixture.hpp"

#include "renderer/device.hpp"
#include "renderer/pipeline.hpp"
#include "renderer/render_pass.hpp"
#include "renderer/shader_library.hpp"
#include "renderer/swap_chain.hpp"

#include <array>
#include <stdexcept>

namespace Renderer::Test
{
    namespace
    {
        constexpr VkClearColorValue clearColor { { 0.1f, 0.1f, 0.1f, 1.0f } };

        void drawFrames(Vulkan& vulkan, const Pipeline& pipeline, int count)
        {
            for (int frame = 0; frame < count; ++frame) {
                glfwPollEvents();
                const VkCommandBuffer commandBuffer =
                    vulkan.BeginFrame(clearColor);
                if (commandBuffer == VK_NULL_HANDLE)
                    continue;
                pipeline.Bind(commandBuffer);
                vkCmdDraw(commandBuffer, 3, 1, 0, 0);
                vulkan.EndFrame();
            }
        }
    } // namespace

    TEST_F(VulkanFixture, DestroyWithoutInit)
    {
        EXPECT_NO_THROW({ const Vulkan vulkan { m_window }; });
    }

    TEST_F(VulkanFixture, ValidationLayerFollowsBuildType)
    {
        const Vulkan vulkan { m_window };
#ifdef NDEBUG
        EXPECT_FALSE(vulkan.IsValidationLayerEnabled());
#else
        EXPECT_TRUE(vulkan.IsValidationLayerEnabled());
#endif
    }

    TEST_F(VulkanFixture, GettersBeforeInitThrow)
    {
        const Vulkan vulkan { m_window };
        EXPECT_FALSE(vulkan.IsInitialized());
        EXPECT_THROW((void)vulkan.GetDevice(), std::logic_error);
        EXPECT_THROW((void)vulkan.GetExtent(), std::logic_error);
    }

    TEST_F(InitializedVulkanFixture, ExposesHandles)
    {
        EXPECT_TRUE(m_vulkan->IsInitialized());
        EXPECT_NE(m_vulkan->GetDevice().GetLogicalDevice(), VK_NULL_HANDLE);
        EXPECT_NE(m_vulkan->GetRenderPass().Get(), VK_NULL_HANDLE);
        EXPECT_NO_THROW((void)m_vulkan->GetDevice().GetGraphicsQueueFamily());

        const SwapChain& swapChain = m_vulkan->GetSwapChain();
        EXPECT_GE(swapChain.GetMinImageCount(), 2u);
        EXPECT_GE(swapChain.GetImageCount(), swapChain.GetMinImageCount());
        EXPECT_GT(m_vulkan->GetExtent().width, 0u);
    }

    TEST_F(InitializedVulkanFixture, DrawsFrames)
    {
        ShaderLibrary shaders { m_vulkan->GetDevice(), ShaderDir() };
        Pipeline pipeline { m_vulkan->GetDevice(), m_vulkan->GetRenderPass() };
        pipeline.Create({ .Vertex = shaders.Load("triangle.vert"),
                          .Fragment = shaders.Load("triangle.frag") });

        ASSERT_NO_THROW(drawFrames(*m_vulkan, pipeline, 5));
        m_vulkan->WaitIdle();
    }

    TEST_F(InitializedVulkanFixture, DrawsAfterResize)
    {
        ShaderLibrary shaders { m_vulkan->GetDevice(), ShaderDir() };
        Pipeline pipeline { m_vulkan->GetDevice(), m_vulkan->GetRenderPass() };
        pipeline.Create({ .Vertex = shaders.Load("triangle.vert"),
                          .Fragment = shaders.Load("triangle.frag") });
        ASSERT_NO_THROW(drawFrames(*m_vulkan, pipeline, 2));

        glfwSetWindowSize(m_window, 400, 300);
        m_vulkan->SetFramebufferResized();
        ASSERT_NO_THROW(drawFrames(*m_vulkan, pipeline, 3));
        m_vulkan->WaitIdle();
    }

    TEST_F(InitializedVulkanFixture, FrameCallsMustAlternate)
    {
        EXPECT_THROW(m_vulkan->EndFrame(), std::logic_error);

        const VkCommandBuffer commandBuffer = m_vulkan->BeginFrame(clearColor);
        ASSERT_NE(commandBuffer, VK_NULL_HANDLE);
        EXPECT_THROW((void)m_vulkan->BeginFrame(clearColor), std::logic_error);
        m_vulkan->EndFrame();
        m_vulkan->WaitIdle();
    }

    TEST_F(InitializedVulkanFixture, PipelineChecksPushConstantSize)
    {
        ShaderLibrary shaders { m_vulkan->GetDevice(), ShaderDir() };
        Pipeline pipeline { m_vulkan->GetDevice(), m_vulkan->GetRenderPass() };
        pipeline.Create({ .Vertex = shaders.Load("triangle.vert"),
                          .Fragment = shaders.Load("triangle.frag"),
                          .PushConstantSize = 8 });

        const VkCommandBuffer commandBuffer = m_vulkan->BeginFrame(clearColor);
        ASSERT_NE(commandBuffer, VK_NULL_HANDLE);
        const std::array<float, 4> data {};
        EXPECT_NO_THROW(pipeline.PushConstants(commandBuffer, data.data(), 8));
        EXPECT_THROW(pipeline.PushConstants(commandBuffer, data.data(), 16),
                     std::runtime_error);
        m_vulkan->EndFrame();
        m_vulkan->WaitIdle();
    }
} // namespace Renderer::Test
