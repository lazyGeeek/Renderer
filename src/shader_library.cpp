#include "renderer/shader_library.hpp"

#include <chrono>
#include <format>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace Renderer
{
    namespace
    {
        // A file younger than this may still be being written by the compiler.
        constexpr std::chrono::milliseconds settleTime { 200 };
    } // namespace

    ShaderLibrary::ShaderLibrary(const Device& device,
                                 std::filesystem::path directory)
        : m_device { device }, m_directory { std::move(directory) }
    {}

    const Shader& ShaderLibrary::Load(std::string_view name)
    {
        auto it = m_shaders.find(name);
        if (it == m_shaders.end())
            it = m_shaders.emplace(std::string { name }, Entry {}).first;
        Entry& entry = it->second;
        if (entry.Program)
            return *entry.Program;

        const std::filesystem::path path = GetPath(name);
        const std::optional<EShaderType> type = ShaderTypeFromPath(path);
        if (!type) {
            m_shaders.erase(it);
            throw std::runtime_error(
                std::format("[ShaderLibrary] '{}' doesn't name a shader stage, "
                            "e.g. '{}.vert'",
                            name, name));
        }

        std::error_code error;
        entry.WriteTime = std::filesystem::last_write_time(path, error);
        if (error) {
            entry.WriteTime = std::filesystem::file_time_type::min();
            throw std::runtime_error(
                std::format("[ShaderLibrary] {} doesn't exist", path.string()));
        }

        entry.Program = std::make_unique<Shader>(
            m_device, ShaderInfo { .FilePath = path, .Type = *type });
        return *entry.Program;
    }

    bool ShaderLibrary::PollChanges()
    {
        const auto now = std::filesystem::file_time_type::clock::now();
        bool changed = false;

        for (auto& [name, entry] : m_shaders) {
            std::error_code error;
            const auto writeTime =
                std::filesystem::last_write_time(GetPath(name), error);
            if (error || writeTime == entry.WriteTime ||
                now - writeTime < settleTime)
                continue;

            entry.Program = nullptr;
            entry.WriteTime = writeTime;
            changed = true;
        }
        return changed;
    }

    std::filesystem::path ShaderLibrary::GetPath(std::string_view name) const
    {
        return m_directory / std::format("{}.spv", name);
    }

    const std::filesystem::path& ShaderLibrary::GetDirectory() const
    {
        return m_directory;
    }

    bool ShaderLibrary::IsLoaded(std::string_view name) const
    {
        const auto it = m_shaders.find(name);
        return it != m_shaders.end() && it->second.Program != nullptr;
    }

    void ShaderLibrary::Clear()
    {
        m_shaders.clear();
    }
} // namespace Renderer
