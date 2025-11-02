//
// Created by radue on 10/24/2024.
//

#include "core/window.h"
#include "core/input.h"
#include "core/runtime.h"
#include "core/device.h"
#include "core/physicalDevice.h"
#include "core/scheduler.h"

#include "engine.h"

#include "gui/container.h"
#include "gui/layer.h"
#include "gui/components/text.h"

namespace Coral {
    Engine::Engine() {
        const auto windowCreateInfo = Core::Window::CreateInfo {
            .title = "Coral",
            .extent = { 1920u, 1080u },
            .resizable = true,
            .fullscreen = false
        };

        m_window = std::make_unique<Core::Window>(windowCreateInfo);

        const auto runtimeCreateInfo = Core::Runtime::CreateInfo {
            .deviceFeatures = vk::PhysicalDeviceFeatures()
	            .setSamplerAnisotropy(true)
	            .setFragmentStoresAndAtomics(true)
	            .setFillModeNonSolid(true)
	            .setVertexPipelineStoresAndAtomics(true),
            .instanceLayers = {
                "VK_LAYER_KHRONOS_validation",
            },
            .instanceExtensions = {
                VK_EXT_DEBUG_UTILS_EXTENSION_NAME
            },
            .deviceExtensions = {
                VK_KHR_SWAPCHAIN_EXTENSION_NAME,
                VK_EXT_MESH_SHADER_EXTENSION_NAME,
            },
            .deviceLayers = {
                "VK_LAYER_KHRONOS_validation",
            },
            .requiredQueueFamilies = {
                vk::QueueFlagBits::eGraphics,
                vk::QueueFlagBits::eCompute,
                vk::QueueFlagBits::eTransfer,
            },
        };

        m_runtime = std::make_unique<Core::Runtime>(runtimeCreateInfo);
        m_device = std::make_unique<Core::Device>();

        const auto schedulerCreateInfo = Core::Scheduler::CreateInfo {
            .minImageCount = m_runtime->PhysicalDevice().SurfaceCapabilities().minImageCount,
            .imageCount = 5,
            .multiSampling = vk::SampleCountFlagBits::e2,
        };

        m_scheduler = std::make_unique<Core::Scheduler>(schedulerCreateInfo);
    }


    struct Test final : Reef::Layer {
        explicit Test(String name) : m_name(std::move(name)) {}

        void OnGUIAttach() override
        {
            auto elements = std::initializer_list<Reef::Element*> {
                new Reef::Text("Hello World", Reef::Text::Style()
                    .setColor(Colors::white)
                    .setFontSize(20.f)
                    .setVerticalAlignment(Reef::Text::VerticalAlignment::Middle)
                    .setHorizontalAlignment(Reef::Text::HorizontalAlignment::Center)),
                new Reef::Element(
                    {
                        .padding = { 0.f, 0.f },
                        .cornerRadius = 5.f,
                        .backgroundColor = Colors::lightGreen[600],
                    }
                ),
                new Reef::Element(
                    {
                        .padding = { 0.f, 0.f },
                        .cornerRadius = 5.f,
                        .backgroundColor = Colors::lightGreen[600],
                    }
                )
            };

            AddWindow(
                m_name,
                Reef::Style {
                    .padding = {15.f, 15.f },
                    // .cornerRadius = 15.f,
                    .backgroundColor = Colors::red,
                },
                std::initializer_list {
                    new Reef::Element({
                            .padding = { 10.f, 10.f },
                            .cornerRadius = 10.f,
                            .backgroundColor = Colors::amber[600],
                            .direction = Reef::Axis::Vertical,
                        },{
                            new Reef::Element(
                                {
                                        .padding = { 0.f, 0.f },
                                        .cornerRadius = 5.f,
                                        .backgroundColor = Colors::lightGreen[600],
                                }, elements
                            ),
                            // (new Reef::DynamicText<std::function<float()>, std::function<float()>>("Current FPS: {:f}\nCurrent delta time: {:f}", Core::Window::Get().CurrentFPS, Core::Window::Get().DeltaTime))
                            //     ->setTextStyle(Reef::Text::Style()
                            //         .setColor(Colors::white)
                            //         .setFontSize(16.f)
                            //         .setVerticalAlignment(Reef::Text::VerticalAlignment::Middle)
                            //         .setHorizontalAlignment(Reef::Text::HorizontalAlignment::Center)),
                        }
                    ),
                }
            );
        }
    private:
        String m_name;
    };

    void Engine::Run() const {
        Input::Setup();

        Reef::Container<Test> testLayer("Test Layer");

        while (!m_window->ShouldClose()) {
        	m_window->PollEvents();
        	m_window->UpdateDeltaTime();

            if (!m_window->IsPaused()) {
                // m_scheduler->Update(m_window->DeltaTime());
                m_scheduler->Draw();
            }

            Input::Update();
        }
        Context::Device()->waitIdle();
    }
}

