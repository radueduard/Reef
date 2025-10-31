//
// Created by radue on 11/3/2024.
//

#include "manager.h"

#include <iostream>

#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <imnodes.h>
#include <magic_enum/magic_enum.hpp>

#include "context.h"
#include "layer.h"
#include "core/scheduler.h"
#include "core/window.h"
#include "graphics/renderPass.h"
#include "memory/descriptor/pool.h"

#include "IconsFontAwesome6.h"

static void check_vk_result(VkResult err) {
    if (err == VK_SUCCESS)
        return;

    std::cerr << "[ImGui] Error: " << vk::to_string(static_cast<vk::Result>(err)) << std::endl;

    if (err < 0)
        abort();
}



namespace Coral::Reef {
	std::string GetFontPath(const FontType type) {
		switch (type) {
		case FontType::Regular:
			return "assets/fonts/Roboto-Regular.ttf";
		case FontType::Black:
			return "assets/fonts/Roboto-Black.ttf";
		case FontType::Bold:
			return "assets/fonts/Roboto-Bold.ttf";
		case FontType::Light:
			return "assets/fonts/Roboto-Light.ttf";
		case FontType::Italic:
			return "assets/fonts/Roboto-Italic.ttf";
		case FontType::Medium:
			return "assets/fonts/Roboto-Medium.ttf";
		default:
			throw std::runtime_error("Unknown font type");
		}
	}

    Manager::Manager(const CreateInfo& createInfo)
        : m_queue(createInfo.queue), m_renderPass(createInfo.renderPass), m_frameCount(createInfo.frameCount),
          m_sampleCount(createInfo.sampleCount), m_imageFormat(createInfo.imageFormat)
    {
		static bool firstInstance = true;
		if (!firstInstance)
		{
			throw std::runtime_error("Only one instance of Manager is allowed");
		}
		firstInstance = false;
		Context::m_guiManager = this;

        InitDescriptorPool();

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImNodes::CreateContext();
        ImGuiIO &io = ImGui::GetIO(); (void)io;


        AddFont("assets/fonts/Roboto-Regular.ttf", 13, io.Fonts->GetGlyphRangesDefault());

        // for (int baseFontSize = 8; baseFontSize <= 32; baseFontSize++) {
        //     const auto fontSize = static_cast<float>(baseFontSize);
        //     AddFont("assets/fonts/Roboto-Light.ttf", fontSize, io.Fonts->GetGlyphRangesDefault());
        //     AddFont("assets/fonts/Roboto-Medium.ttf", fontSize, io.Fonts->GetGlyphRangesDefault());
        //     AddFont("assets/fonts/Roboto-Regular.ttf", fontSize, io.Fonts->GetGlyphRangesDefault());
        //     AddFont("assets/fonts/Roboto-Bold.ttf", fontSize, io.Fonts->GetGlyphRangesDefault());
        //     AddFont("assets/fonts/Roboto-Italic.ttf", fontSize, io.Fonts->GetGlyphRangesDefault());
        //     AddFont("assets/fonts/Roboto-Black.ttf", fontSize, io.Fonts->GetGlyphRangesDefault());
        // }

        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

        ImGui::StyleColorsDark();

        ImGuiStyle &style = ImGui::GetStyle();
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            style.WindowRounding = 0.0f;
        	style.WindowBorderSize = 0.0f;
        	style.FrameBorderSize = 0.0f;
        	style.WindowPadding = ImVec2(0, 0);
        	// style.FramePadding = ImVec2(0, 0);

        	style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        	style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        	style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

			style.WindowBorderSize = 1.0f;
        	style.Colors[ImGuiCol_Border] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        	style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

        	style.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        	style.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

            style.Colors[ImGuiCol_WindowBg] = Colors::transparent;
        }
        style.AntiAliasedFill = true;

        ImGui_ImplGlfw_InitForVulkan(*Core::Window::Get(), true);
        ImGui_ImplVulkan_InitInfo init_info = {
            .Instance = Context::Runtime().Instance(),
            .PhysicalDevice = *Context::Runtime().PhysicalDevice(),
            .Device = *Context::Device(),
            .QueueFamily = m_queue.Family().Index(),
            .Queue = *m_queue,
            .DescriptorPool = **m_descriptorPool,
            .RenderPass = *m_renderPass,
            .MinImageCount = 2,
            .ImageCount = m_frameCount,
            .MSAASamples = static_cast<VkSampleCountFlagBits>(m_sampleCount),
            .PipelineCache = nullptr,
            .Subpass = 0,
            .Allocator = nullptr,
            .CheckVkResultFn = check_vk_result,
        };
        ImGui_ImplVulkan_Init(&init_info);

        io.FontDefault = GetFont(FontType::Regular, 13.0f);
    }

    Manager::~Manager() {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImNodes::DestroyContext();
        ImGui::DestroyContext();
        m_descriptorPool.reset();
    }

    void Manager::AddLayer(Layer *layer) {
        m_layers.emplace_back(layer);
    }

    void Manager::RemoveLayer(Layer *layer) {
        std::erase(m_layers, layer);
    }

    void Manager::Update(const float deltaTime) {
        for (auto& [fontType, size] : m_fontRequests) {
            AddFont(GetFontPath(fontType), size, ImGui::GetIO().Fonts->GetGlyphRangesDefault());
        }
        if (!m_fontRequests.empty()) {
            ImGui::GetIO().Fonts->Build();
            ImGui_ImplVulkan_CreateFontsTexture();
            m_fontRequests.clear();
        }
        for (auto* layer : m_layers) {
            layer->OnGUIUpdate();
        }
    }

    void Manager::Render(const Core::CommandBuffer& commandBuffer) {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    	m_frameStarted = true;

        static ImGuiDockNodeFlags dockSpaceFlags = ImGuiDockNodeFlags_NoWindowMenuButton;

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);

		constexpr ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDocking
        	| ImGuiWindowFlags_NoTitleBar
			| ImGuiWindowFlags_NoCollapse
			| ImGuiWindowFlags_NoResize
			| ImGuiWindowFlags_NoMove
			| ImGuiWindowFlags_NoBringToFrontOnFocus;

        ImGui::Begin("DockSpace Demo", nullptr, window_flags);

        const ImGuiID dockSpaceId = ImGui::GetID("MainDockSpace");
        ImGui::DockSpace(dockSpaceId, ImVec2(0.0f, 0.0f), dockSpaceFlags);

        for (const auto* layer : m_layers) {
            layer->OnGUIRender();
        }

        ImGui::End();

        ImGui::Render();
		m_frameStarted = false;

        ImDrawData* draw_data = ImGui::GetDrawData();
        if (const bool main_is_minimized = draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f; !main_is_minimized) {
            ImGui_ImplVulkan_RenderDrawData(draw_data, *commandBuffer);
        }

        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
        }
    }

    void Manager::InitDescriptorPool() {
        m_descriptorPool = Memory::Descriptor::Pool::Builder()
            .AddPoolSize(vk::DescriptorType::eSampler, 1000)
            .AddPoolSize(vk::DescriptorType::eCombinedImageSampler, 1000)
            .AddPoolSize(vk::DescriptorType::eSampledImage, 1000)
            .AddPoolSize(vk::DescriptorType::eStorageImage, 1000)
            .AddPoolSize(vk::DescriptorType::eUniformTexelBuffer, 1000)
            .AddPoolSize(vk::DescriptorType::eStorageTexelBuffer, 1000)
            .AddPoolSize(vk::DescriptorType::eUniformBuffer, 1000)
            .AddPoolSize(vk::DescriptorType::eStorageBuffer, 1000)
            .AddPoolSize(vk::DescriptorType::eUniformBufferDynamic, 1000)
            .AddPoolSize(vk::DescriptorType::eStorageBufferDynamic, 1000)
            .AddPoolSize(vk::DescriptorType::eInputAttachment, 1000)
            .PoolFlags(vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet)
            .MaxSets(1000)
            .Build();
    }

    void Manager::AddFont(std::string path, const float size, const ImWchar* ranges) {
        const std::string runPath = std::filesystem::current_path().string() + "/";
        path = runPath + path;
        const std::string iconPath = runPath + FONT_ICON_FILE_NAME_FAS;
        const float iconFontSize = size * 2.0f / 3.0f; // FontAwesome fonts need to have their sizes reduced by 2.0f/3.0f in order to align correctly

        std::string name = path.substr(path.find_last_of('/') + 1);
        name = name.substr(name.find_last_of('-') + 1);
        name = name.substr(0, name.find_last_of('.'));
        name += "_" + std::to_string(size);

        ImFontConfig config;
        strcpy(config.Name, name.c_str());
        config.MergeMode = false;
        config.PixelSnapH = true;

        ImGui::GetIO().Fonts->AddFontFromFileTTF(path.c_str(), size, &config, ranges);
        config.MergeMode = true;
        config.GlyphMinAdvanceX = iconFontSize;
        static constexpr ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
        ImGui::GetIO().Fonts->AddFontFromFileTTF(iconPath.c_str(), iconFontSize, &config, icons_ranges);


    }

    void Manager::RequestFont(FontType type, float size) {
    	if (m_frameStarted) {
    		m_fontRequests.emplace_back(type, size);
    	} else {
    		AddFont(GetFontPath(type), size, ImGui::GetIO().Fonts->GetGlyphRangesDefault());
    	}
    }

    ImFont* Manager::GetFont(const FontType type, const float size) {
        const std::string fontName = std::string(magic_enum::enum_name(type).data()) + "_" + std::to_string(size);
        for (const auto font : ImGui::GetIO().Fonts->Fonts) {
            if (strcmp(font->ConfigData->Name, fontName.c_str()) == 0) {
                return font;
            }
        }
        RequestFont(type, size);
        return ImGui::GetIO().Fonts->Fonts.back();
    }
}
