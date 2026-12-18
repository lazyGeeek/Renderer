#include "renderer/debug_messanger.hpp"

#include <atomic>
#include <iostream>
namespace Renderer
{
    namespace
    {
        std::atomic<uint32_t> errorCount { 0 };
    } // namespace

    static VKAPI_ATTR VkBool32 VKAPI_CALL
    debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                  VkDebugUtilsMessageTypeFlagsEXT /*messageType*/,
                  const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
                  void* /*pUserData*/)
    {
        if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
            ++errorCount;
        std::cerr << "Validation layer: " << callbackData->pMessage << '\n';
        return VK_FALSE;
    }

    VkResult createDebugUtilsMessengerEXT(
        VkInstance instance,
        const VkDebugUtilsMessengerCreateInfoEXT* createInfo,
        const VkAllocationCallbacks* allocator,
        VkDebugUtilsMessengerEXT* debugMessenger)
    {
        auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        if (func != nullptr)
            return func(instance, createInfo, allocator, debugMessenger);
        else
            return VK_ERROR_EXTENSION_NOT_PRESENT;
    }

    void destroyDebugUtilsMessengerEXT(VkInstance instance,
                                       VkDebugUtilsMessengerEXT debugMessenger,
                                       const VkAllocationCallbacks* allocator)
    {
        auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (func != nullptr)
            func(instance, debugMessenger, allocator);
    }

    DebugMessanger::DebugMessanger(const VkInstance& instance)
        : m_instance { instance }
    {}

    DebugMessanger::~DebugMessanger()
    {
        Destroy();
    }

    uint32_t DebugMessanger::GetErrorCount()
    {
        return errorCount.load();
    }

    void DebugMessanger::Create()
    {
        VkDebugUtilsMessengerCreateInfoEXT createInfo {};
        PopulateDebugMessengerCreateInfo(createInfo);

        if (createDebugUtilsMessengerEXT(m_instance, &createInfo, nullptr,
                                         &m_debugMessenger) != VK_SUCCESS)
            throw std::runtime_error(
                "Failed to create debug utils messanger ext");
    }

    void DebugMessanger::Destroy()
    {
        if (m_debugMessenger != VK_NULL_HANDLE) {
            destroyDebugUtilsMessengerEXT(m_instance, m_debugMessenger,
                                          nullptr);
            m_debugMessenger = VK_NULL_HANDLE;
        }
    }

    void DebugMessanger::PopulateDebugMessengerCreateInfo(
        VkDebugUtilsMessengerCreateInfoEXT& createInfo)
    {
        createInfo.sType =
            VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

        createInfo.messageSeverity =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

        createInfo.messageType =
            VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

        createInfo.pfnUserCallback = debugCallback;
    }
} // namespace Renderer
