//
// Created by radue on 10/13/2024.
//

#include "runtime.h"

#include <iostream>

#include "context.h"
#include "physicalDevice.h"
#include "window.h"

#include "extensions/debugUtils.h"

#include <iostream>
#include <string>

static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData) {

    // Choose color: performance overrides severity (blue), then error (red), warning (yellow), info/verbose (white)
    const char* color = "\x1b[37m"; // white default
    if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT) {
        color = "\x1b[34m"; // blue
    } else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        color = "\x1b[31m"; // red
    } else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        color = "\x1b[33m"; // yellow
    } else {
        color = "\x1b[37m"; // white for info/verbose
    }

    // Build severity label
    std::string severityLabel;
    if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        severityLabel = "ERROR";
    } else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        severityLabel = "WARNING";
    } else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
        severityLabel = "INFO";
    } else {
        severityLabel = "VERBOSE";
    }

    // Build type label(s)
    std::string typeLabel;
    bool first = true;
    if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT) {
        typeLabel += "GENERAL"; first = false;
    }
    if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT) {
        if (!first) typeLabel += "|"; typeLabel += "VALIDATION"; first = false;
    }
    if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT) {
        if (!first) typeLabel += "|"; typeLabel += "PERFORMANCE"; first = false;
    }
#ifdef VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT
    if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT) {
        if (!first) typeLabel += "|"; typeLabel += "DEVICE_ADDRESS_BINDING";
    }
#endif

    // Print colored message and reset color
    std::cerr << color << "[" << severityLabel << "][" << typeLabel << "] " << pCallbackData->pMessage << "\x1b[0m" << std::endl;

    // Return VK_FALSE so Vulkan does not abort the call that triggered the callback
    return messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT ? VK_TRUE : VK_FALSE;
}

namespace Coral::Core {
    Runtime::Runtime(const CreateInfo &createInfo) {
        static bool firstInstance = true;
        if (!firstInstance)
        {
            throw std::runtime_error("Runtime instance already exists!");
        }
        Context::m_runtime = this;

        m_deviceFeatures = createInfo.deviceFeatures;
        m_deviceExtensions = createInfo.deviceExtensions;
        m_deviceLayers = createInfo.deviceLayers;
        m_instanceExtensions = createInfo.instanceExtensions;
        m_instanceLayers = createInfo.instanceLayers;
        m_requiredQueueFamilies = createInfo.requiredQueueFamilies;

        CreateInstance();
        Ext::DebugUtils::ImportFunctions(m_instance);

        SetupDebugMessenger();
        SelectPhysicalDevice();
    }

    Runtime::~Runtime() {
        m_physicalDevice.reset();
        m_instance.destroySurfaceKHR(m_surface);
        destroyDebugMessenger();
        m_instance.destroy();
    }

    void Runtime::CreateInstance() {
        constexpr auto appInfo = vk::ApplicationInfo()
            .setPApplicationName("Vulkan Application")
            .setApplicationVersion(VK_MAKE_VERSION(1, 0, 0))
            .setPEngineName("Vulkan Graphics Engine")
            .setEngineVersion(VK_MAKE_VERSION(1, 0, 0))
            .setApiVersion(VK_API_VERSION_1_3);

        const auto windowExtensions = Window::Get().GetRequiredExtensions();
        m_instanceExtensions.insert(m_instanceExtensions.end(), windowExtensions.begin(), windowExtensions.end());

        const auto createInfo = vk::InstanceCreateInfo()
            .setPApplicationInfo(&appInfo)
            .setPEnabledExtensionNames(m_instanceExtensions)
            .setPEnabledLayerNames(m_instanceLayers);

        m_instance = vk::createInstance(createInfo);
    }

    void Runtime::SetupDebugMessenger() {
        const auto debugCreateInfo = vk::DebugUtilsMessengerCreateInfoEXT()
            .setMessageSeverity(
                vk::DebugUtilsMessageSeverityFlagBitsEXT::eError |
                vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose)
                // vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo)
            .setMessageType(
                vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
                vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation)
            .setPfnUserCallback(reinterpret_cast<vk::PFN_DebugUtilsMessengerCallbackEXT>(debugCallback));

        Ext::DebugUtils::createDebugUtilsMessengerEXT(m_instance, debugCreateInfo, nullptr, &m_debugMessenger);
    }

    void Runtime::destroyDebugMessenger() const {
        Ext::DebugUtils::destroyDebugUtilsMessengerEXT(m_instance, m_debugMessenger, nullptr);
    }

    void Runtime::SelectPhysicalDevice() {
        m_surface = Window::Get().CreateSurface(m_instance);
        m_physicalDevices = m_instance.enumeratePhysicalDevices();
        for (const auto physicalDeviceCandidate : m_physicalDevices) {
            const PhysicalDevice::CreateInfo createInfo = {
                .runtime = *this,
                .physicalDevice = physicalDeviceCandidate,
                .surface = m_surface,
            };

            if (auto physicalDevice = std::make_unique<Core::PhysicalDevice>(createInfo); physicalDevice->isSuitable()) {
                if (physicalDevice->m_properties.deviceType != vk::PhysicalDeviceType::eDiscreteGpu) {
                    continue;
                }

                // Print physical device information
                std::cout << "Selected physical device: " << physicalDevice->m_properties.deviceName << std::endl;
                std::cout << "Device type: " << vk::to_string(physicalDevice->m_properties.deviceType) << std::endl;

                m_physicalDevice = std::move(physicalDevice);
                return;
            }
        }
        if (!m_physicalDevice) {
            throw std::runtime_error("Failed to find a suitable physical device!");
        }
    }
}