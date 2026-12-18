#include "vulkan_fixture.hpp"

#include "renderer/shader_library.hpp"

#include <chrono>
#include <format>
#include <fstream>
#include <stdexcept>

namespace Renderer::Test
{
    TEST(ShaderTypeFromPath, UsesTheStageExtension)
    {
        EXPECT_EQ(ShaderTypeFromPath("triangle.vert"), EShaderType::Vertex);
        EXPECT_EQ(ShaderTypeFromPath("dir/triangle.frag.spv"),
                  EShaderType::Fragment);
        EXPECT_EQ(ShaderTypeFromPath("a.geom"), EShaderType::Geometry);
        EXPECT_EQ(ShaderTypeFromPath("a.comp"), EShaderType::Compute);
        EXPECT_EQ(ShaderTypeFromPath("a.tesc"),
                  EShaderType::TessellationControl);
        EXPECT_EQ(ShaderTypeFromPath("a.tese"),
                  EShaderType::TessellationEvaluation);
        EXPECT_FALSE(ShaderTypeFromPath("triangle.spv"));
        EXPECT_FALSE(ShaderTypeFromPath("triangle"));
    }

    class ShaderLibraryTests : public InitializedVulkanFixture
    {
    protected:
        void SetUp() override
        {
            InitializedVulkanFixture::SetUp();
            if (IsSkipped() || HasFailure())
                return;

            m_directory = std::filesystem::temp_directory_path() /
                          std::format("renderer_shaders_{}",
                                      ::testing::UnitTest::GetInstance()
                                          ->current_test_info()
                                          ->name());
            std::filesystem::remove_all(m_directory);
            std::filesystem::create_directories(m_directory);
            std::filesystem::copy_file(ShaderDir() / "triangle.vert.spv",
                                       m_directory / "triangle.vert.spv");
            m_library = std::make_unique<ShaderLibrary>(m_vulkan->GetDevice(),
                                                        m_directory);
        }

        void TearDown() override
        {
            m_library = nullptr;
            if (!m_directory.empty())
                std::filesystem::remove_all(m_directory);
            InitializedVulkanFixture::TearDown();
        }

        std::filesystem::path m_directory;
        std::unique_ptr<ShaderLibrary> m_library;
    };

    TEST_F(ShaderLibraryTests, LoadsAndKeepsShaders)
    {
        EXPECT_EQ(m_library->GetPath("triangle.vert"),
                  m_directory / "triangle.vert.spv");
        EXPECT_FALSE(m_library->IsLoaded("triangle.vert"));

        const Shader& shader = m_library->Load("triangle.vert");
        EXPECT_EQ(shader.GetInfo().Type, EShaderType::Vertex);
        EXPECT_NE(shader.GetModule(), VK_NULL_HANDLE);
        EXPECT_TRUE(m_library->IsLoaded("triangle.vert"));
        EXPECT_EQ(&m_library->Load("triangle.vert"), &shader);

        m_library->Clear();
        EXPECT_FALSE(m_library->IsLoaded("triangle.vert"));
    }

    TEST_F(ShaderLibraryTests, RejectsBadShaders)
    {
        EXPECT_THROW((void)m_library->Load("missing.frag"), std::runtime_error);
        EXPECT_THROW((void)m_library->Load("triangle"), std::runtime_error);

        std::ofstream { m_directory / "broken.frag.spv" } << "not SPIR-V!";
        EXPECT_THROW((void)m_library->Load("broken.frag"), std::runtime_error);
        EXPECT_FALSE(m_library->IsLoaded("broken.frag"));
    }

    TEST_F(ShaderLibraryTests, PollChangesDropsRewrittenShaders)
    {
        (void)m_library->Load("triangle.vert");
        EXPECT_FALSE(m_library->PollChanges());

        const auto path = m_directory / "triangle.vert.spv";
        std::filesystem::last_write_time(
            path,
            std::filesystem::last_write_time(path) - std::chrono::seconds(5));
        EXPECT_TRUE(m_library->PollChanges());
        EXPECT_FALSE(m_library->IsLoaded("triangle.vert"));
        EXPECT_NO_THROW((void)m_library->Load("triangle.vert"));
        EXPECT_FALSE(m_library->PollChanges());
    }

    TEST_F(ShaderLibraryTests, PollChangesWatchesFailedLoads)
    {
        const auto path = m_directory / "late.vert.spv";
        EXPECT_THROW((void)m_library->Load("late.vert"), std::runtime_error);

        std::ofstream { path } << "not SPIR-V!";
        std::filesystem::last_write_time(
            path, std::filesystem::file_time_type::clock::now() -
                      std::chrono::seconds(5));
        EXPECT_TRUE(m_library->PollChanges());
        EXPECT_THROW((void)m_library->Load("late.vert"), std::runtime_error);

        std::filesystem::copy_file(
            m_directory / "triangle.vert.spv", path,
            std::filesystem::copy_options::overwrite_existing);
        std::filesystem::last_write_time(
            path, std::filesystem::file_time_type::clock::now() -
                      std::chrono::seconds(2));
        EXPECT_TRUE(m_library->PollChanges());
        EXPECT_NO_THROW((void)m_library->Load("late.vert"));
        EXPECT_TRUE(m_library->IsLoaded("late.vert"));
    }
} // namespace Renderer::Test
