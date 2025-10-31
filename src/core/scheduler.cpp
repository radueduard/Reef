//
// Created by radue on 10/14/2024.
//

#include "scheduler.h"

#include "graphics/renderPass.h"
#include "memory/descriptor/pool.h"


namespace Coral::Core {
    Frame::Frame(const uint32_t imageIndex, const Core::Queue& queue)
        : m_imageIndex(imageIndex), m_queue(queue)
    {
        m_imageAvailable = Context::Device()->createSemaphore({});
        m_readyToPresent = Context::Device()->createSemaphore({});
        // m_inFlightFence = Context::Device()->createFence(vk::FenceCreateInfo().setFlags(vk::FenceCreateFlagBits::eSignaled));
    	// m_queue = Context::Device().RequestQueue(vk::QueueFlagBits::eGraphics);
    	// m_finalImageTransferCommandBuffer = Context::Device().RequestCommandBuffer(*m_queue);

    	m_finalImageTransferCommandBuffer = Context::Device().RequestCommandBuffer(m_queue);

    }

    Frame::~Frame() {
        Context::Device()->destroySemaphore(m_imageAvailable);
        Context::Device()->destroySemaphore(m_readyToPresent);
        // Context::Device()->destroyFence(m_inFlightFence);
    }

    Scheduler::Scheduler(const CreateInfo& createInfo)
        : m_imageCount(createInfo.imageCount), m_multiSampling(createInfo.multiSampling)
    {
        static bool firstInstance = true;
        if (!firstInstance)
        {
            throw std::runtime_error("Scheduler instance already exists!");
        }
        firstInstance = false;
        Context::m_scheduler = this;

        m_queue = Context::Device().RequestQueue(vk::QueueFlagBits::eGraphics);
        CreateFrames();

        const auto swapChainCreateInfo = Graphics::SwapChain::CreateInfo {
            .minImageCount = createInfo.minImageCount,
            .imageCount = m_imageCount,
            .sampleCount = createInfo.multiSampling,
        };
        m_swapChain = std::make_unique<Graphics::SwapChain>(swapChainCreateInfo);


        for (uint32_t i = 0; i < m_imageCount; i++) {
            m_commandBuffers.emplace_back(Context::Device().RequestCommandBuffer(*m_queue));
        }

        CreateRenderPass();

        const auto guiCreateInfo = Reef::Manager::CreateInfo {
            .queue = *m_queue,
            .renderPass = *m_renderPass,
            .frameCount = m_imageCount,
            .imageFormat = vk::Format::eB8G8R8A8Unorm,
            .sampleCount = m_multiSampling
        };

        m_manager = std::make_unique<Reef::Manager>(guiCreateInfo);
        // m_viewport = Reef::MakeContainer<Reef::Viewport>(finalRenderPass);

        CreateDescriptorPool();
    }

    Scheduler::~Scheduler() {
        Context::Device()->waitIdle();
    }

    void Scheduler::CreateRenderPass() {
        auto windowSize = Window::Get().Extent();
        Math::Vector3u extent = { static_cast<u32>(windowSize.width), static_cast<u32>(windowSize.height), 1u };

        for (uint32_t i = 0; i < m_imageCount; i++) {
            m_images.emplace_back(Memory::Image::Builder()
                .Format(m_swapChain->ImageFormat())
                .Extent(extent)
                .UsageFlags(vk::ImageUsageFlagBits::eColorAttachment)
                .UsageFlags(vk::ImageUsageFlagBits::eTransferSrc)
                .SampleCount(m_multiSampling)
                .InitialLayout(vk::ImageLayout::eColorAttachmentOptimal)
                .Build());
        }

        auto colorDescription = vk::AttachmentDescription()
            .setFormat(vk::Format::eB8G8R8A8Unorm)
            .setSamples(m_multiSampling)
            .setLoadOp(vk::AttachmentLoadOp::eClear)
            .setStoreOp(vk::AttachmentStoreOp::eStore)
            .setStencilLoadOp(vk::AttachmentLoadOp::eDontCare)
            .setStencilStoreOp(vk::AttachmentStoreOp::eDontCare)
            .setInitialLayout(vk::ImageLayout::eColorAttachmentOptimal)
            .setFinalLayout(vk::ImageLayout::eColorAttachmentOptimal);

        // auto resolveDescription = vk::AttachmentDescription()
        //     .setFormat(m_swapChain->ImageFormat())
        //     .setSamples(vk::SampleCountFlagBits::e1)
        //     .setLoadOp(vk::AttachmentLoadOp::eDontCare)
        //     .setStoreOp(vk::AttachmentStoreOp::eStore)
        //     .setStencilLoadOp(vk::AttachmentLoadOp::eDontCare)
        //     .setStencilStoreOp(vk::AttachmentStoreOp::eDontCare)
        //     .setInitialLayout(vk::ImageLayout::eUndefined)
        //     .setFinalLayout(vk::ImageLayout::ePresentSrcKHR);

        auto colorReference = vk::AttachmentReference()
            .setAttachment(0)
            .setLayout(vk::ImageLayout::eColorAttachmentOptimal);

        // auto resolveReference = vk::AttachmentReference()
        //     .setAttachment(1)
        //     .setLayout(vk::ImageLayout::eColorAttachmentOptimal);

        auto images = std::vector<Memory::Image*>();
        for (const auto& img : m_images) {
            images.push_back(img.get());
        }

        auto color = Graphics::RenderPass::Attachment {
            .description = colorDescription,
            .reference = colorReference,
            .images = images,
            .clearValue = vk::ClearColorValue(std::array { 0.0f, 0.0f, 0.0f, 1.0f })
        };

        // auto resolve = Graphics::RenderPass::Attachment {
        //     .description = resolveDescription,
        //     .reference = resolveReference,
        //     .images = m_swapChain->Images() | std::views::transform([](const auto& img) { return img.get(); }) | std::ranges::to<std::vector<Memory::Image*>>(),
        //     .clearValue = vk::ClearColorValue(std::array { 0.0f, 0.0f, 0.0f, 1.0f })
        // };

        auto subpass = Graphics::RenderPass::Subpass {
            .colorAttachments = { colorReference },
            // .resolveAttachments = { resolveReference }
        };

        m_renderPass = Graphics::RenderPass::Builder()
            .OutputImageIndex(0)
            .Attachment(0, color)
            // .Attachment(1, resolve)
            .Extent({ static_cast<u32>(windowSize.width), static_cast<u32>(windowSize.height) })
            .Subpass(subpass)
            .ImageCount(m_imageCount)
            .Build();
    }

    void Scheduler::CreateDescriptorPool() {
        m_descriptorPool = Memory::Descriptor::Pool::Builder()
            .AddPoolSize(vk::DescriptorType::eUniformBuffer, 100)
            .AddPoolSize(vk::DescriptorType::eStorageBuffer, 100)
            .AddPoolSize(vk::DescriptorType::eCombinedImageSampler, 100)
            .AddPoolSize(vk::DescriptorType::eStorageImage, 100)
            .PoolFlags(vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet)
            .MaxSets(100)
            .Build();
    }

    void Scheduler::CreateFrames() {
        m_frames.reserve(m_imageCount);
        for (uint32_t i = 0; i < m_imageCount; i++) {
            m_frames.emplace_back(std::make_unique<Frame>(i, *m_queue));
        }
    }

    void Scheduler::Draw()
    {
    	auto& frame = CurrentFrame();
    	const auto& fence = frame.InFlightFence();

        if (const auto result = Context::Device()->waitForFences(1, &fence, vk::True, UINT64_MAX); result != vk::Result::eSuccess) {
            throw std::runtime_error("Failed to wait fence: " + vk::to_string(result));
        }

    	if (const auto result = Context::Device()->resetFences(1, &fence); result != vk::Result::eSuccess) {
    	    std::cerr << "Failed to reset fence: " << vk::to_string(result) << std::endl;
    	}

    	if (const auto result = m_swapChain->Acquire(frame);
            result == vk::Result::eErrorOutOfDateKHR || result == vk::Result::eSuboptimalKHR) {

            m_swapChain->Resize(Window::Get().Extent());
    	    m_renderPass->Resize(m_imageCount, Window::Get().Extent());
            return;
        }

        // if (const auto result = GlobalDevice()->waitForFences(1, &fence, vk::True, UINT64_MAX); result != vk::Result::eSuccess) {
        //     throw std::runtime_error("Failed to wait fence: " + vk::to_string(result));
        // }

        const auto& commandBuffer = *m_commandBuffers[frame.ImageIndex()];
        commandBuffer->reset(vk::CommandBufferResetFlagBits::eReleaseResources);
        commandBuffer->begin(vk::CommandBufferBeginInfo().setFlags(vk::CommandBufferUsageFlagBits::eOneTimeSubmit));

        m_renderPass->Begin(commandBuffer, frame.ImageIndex());
        m_manager->Render(commandBuffer);
        m_renderPass->End(commandBuffer);

        commandBuffer->end();

        const auto commandBuffers = std::array { *commandBuffer };

        std::vector waitSemaphores = { frame.ImageAvailable() };
        std::vector waitStages = { vk::PipelineStageFlags(vk::PipelineStageFlagBits::eColorAttachmentOutput) };
        std::vector signalSemaphores = { frame.ReadyToPresent() };

        const auto submitInfo = vk::SubmitInfo()
            .setCommandBuffers(commandBuffers)
            .setWaitSemaphores(waitSemaphores)
            .setSignalSemaphores(signalSemaphores)
            .setWaitDstStageMask(waitStages);

        try {
            (*m_queue)->submit(submitInfo);
            // (*m_queue)->submit(submitInfo, fence);
        } catch (const vk::OutOfDateKHRError&) {
            // Recreate framebuffers
        }

        frame.FinalImageTransferCommandBuffer().Run([&](const CommandBuffer& commandBuffer) {
            const Memory::Image& outputImage = m_renderPass->OutputImage(frame.ImageIndex());
            const Memory::Image& swapChainImage = *m_swapChain->SwapChainImages()[frame.ImageIndex()];

            vk::ImageMemoryBarrier outputImageBarrier = vk::ImageMemoryBarrier()
                .setImage(*outputImage)
                .setSrcAccessMask(vk::AccessFlagBits::eColorAttachmentWrite)
                .setDstAccessMask(vk::AccessFlagBits::eColorAttachmentRead)
                .setOldLayout(vk::ImageLayout::eColorAttachmentOptimal)
                .setNewLayout(vk::ImageLayout::eTransferSrcOptimal)
                .setSubresourceRange(vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1));

            commandBuffer->pipelineBarrier(
                vk::PipelineStageFlagBits::eAllGraphics,
                vk::PipelineStageFlagBits::eAllCommands,
                vk::DependencyFlags(),
                nullptr,
                nullptr,
                { outputImageBarrier }
            );


            if (outputImage.SampleCount() != vk::SampleCountFlagBits::e1) {
                const auto imageResolve = vk::ImageResolve()
                    .setSrcSubresource(vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, 0, 0, 1))
                    .setSrcOffset(vk::Offset3D(0, 0, 0))
                    .setDstSubresource(vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, 0, 0, 1))
                    .setDstOffset(vk::Offset3D(0, 0, 0))
                    .setExtent(vk::Extent3D(outputImage.Extent()));

                commandBuffer->resolveImage(
                    *outputImage,
                    vk::ImageLayout::eTransferSrcOptimal,
                    *swapChainImage,
                    vk::ImageLayout::eTransferDstOptimal,
                    imageResolve
                );
            } else {
                vk::ImageMemoryBarrier swapChainImageMemoryBarrier = vk::ImageMemoryBarrier()
                    .setImage(*swapChainImage)
                    .setSrcAccessMask(vk::AccessFlagBits::eColorAttachmentWrite)
                    .setDstAccessMask(vk::AccessFlagBits::eColorAttachmentWrite)
                    .setOldLayout(vk::ImageLayout::ePresentSrcKHR)
                    .setNewLayout(vk::ImageLayout::eTransferDstOptimal)
                    .setSubresourceRange(vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1));

                commandBuffer->pipelineBarrier(
                    vk::PipelineStageFlagBits::eAllGraphics,
                    vk::PipelineStageFlagBits::eAllCommands,
                    vk::DependencyFlags(),
                    nullptr,
                    nullptr,
                    { swapChainImageMemoryBarrier }
                );

                commandBuffer->copyImage(
                    *outputImage,
                    vk::ImageLayout::eTransferSrcOptimal,
                    *swapChainImage,
                    vk::ImageLayout::eTransferDstOptimal,
                    { vk::ImageCopy()
                        .setSrcSubresource(vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, 0, 0, 1))
                        .setDstSubresource(vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, 0, 0, 1))
                        .setExtent(vk::Extent3D(outputImage.Extent())) }
                );

                swapChainImageMemoryBarrier
                    .setSrcAccessMask(vk::AccessFlagBits::eColorAttachmentWrite)
                    .setDstAccessMask(vk::AccessFlagBits::eColorAttachmentWrite)
                    .setOldLayout(vk::ImageLayout::eTransferDstOptimal)
                    .setNewLayout(vk::ImageLayout::ePresentSrcKHR);

                commandBuffer->pipelineBarrier(
                    vk::PipelineStageFlagBits::eAllGraphics,
                    vk::PipelineStageFlagBits::eAllCommands,
                    vk::DependencyFlags(),
                    nullptr,
                    nullptr,
                    { swapChainImageMemoryBarrier }
                );
            }

            outputImageBarrier
                .setSrcAccessMask(vk::AccessFlagBits::eColorAttachmentRead)
                .setDstAccessMask(vk::AccessFlagBits::eColorAttachmentWrite)
                .setOldLayout(vk::ImageLayout::eTransferSrcOptimal)
                .setNewLayout(vk::ImageLayout::eColorAttachmentOptimal);

            commandBuffer->pipelineBarrier(
                vk::PipelineStageFlagBits::eAllCommands,
                vk::PipelineStageFlagBits::eAllCommands,
                vk::DependencyFlags(),
                nullptr,
                nullptr,
                { outputImageBarrier }
            );
        }, frame.ReadyToPresent());

        if (const auto result = m_swapChain->Present(frame);
            result == vk::Result::eErrorOutOfDateKHR || result == vk::Result::eSuboptimalKHR) {
            m_swapChain->Resize(Window::Get().Extent());
    	    m_renderPass->Resize(m_imageCount, Window::Get().Extent());
        }

        AdvanceFrame();
    }
}
