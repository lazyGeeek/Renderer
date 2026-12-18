#pragma once

#include "renderer/debug_messanger.hpp"
#include "renderer/vulkan.hpp"
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string_view>

namespace Renderer::Test
{
    inline bool IsGpuRequired()
    {
        const char* value = std::getenv("RENDERER_TESTS_REQUIRE_GPU");
        return value != nullptr && *value != '\0' &&
               std::string_view { value } != "0";
    }

    inline std::filesystem::path ShaderDir()
    {
        return RENDERER_TEST_SHADER_DIR;
    }

#define RENDERER_SKIP_WITHOUT_GPU(reason)                                      \
    do {                                                                       \
        if (::Renderer::Test::IsGpuRequired())                                 \
            GTEST_FAIL() << (reason)                                           \
                         << " (RENDERER_TESTS_REQUIRE_GPU is set)";            \
        GTEST_SKIP() << (reason);                                              \
    } while (false)

    class VulkanFixture : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            m_validationErrors = DebugMessanger::GetErrorCount();
            if (glfwInit() == GLFW_FALSE)
                RENDERER_SKIP_WITHOUT_GPU("GLFW could not initialize");
            m_glfwInitialized = true;
            if (glfwVulkanSupported() == GLFW_FALSE)
                RENDERER_SKIP_WITHOUT_GPU("No Vulkan loader or driver");

            glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
            m_window =
                glfwCreateWindow(320, 240, "RendererTests", nullptr, nullptr);
            if (m_window == nullptr)
                RENDERER_SKIP_WITHOUT_GPU("No window could be created");
        }

        void TearDown() override
        {
            if (m_window != nullptr)
                glfwDestroyWindow(m_window);
            if (m_glfwInitialized)
                glfwTerminate();
            EXPECT_EQ(DebugMessanger::GetErrorCount(), m_validationErrors)
                << "The validation layer reported errors";
        }

        GLFWwindow* m_window = nullptr;
        bool m_glfwInitialized = false;
        uint32_t m_validationErrors = 0;
    };

    class InitializedVulkanFixture : public VulkanFixture
    {
    protected:
        void SetUp() override
        {
            VulkanFixture::SetUp();
            if (IsSkipped() || HasFailure())
                return;
            m_vulkan = std::make_unique<Vulkan>(m_window);
            m_vulkan->Init();
        }

        void TearDown() override
        {
            m_vulkan = nullptr;
            VulkanFixture::TearDown();
        }

        std::unique_ptr<Vulkan> m_vulkan;
    };
} // namespace Renderer::Test
