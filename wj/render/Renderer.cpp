#include"Renderer.h"
#include"Logger.h"
#include"RHIDevice.h"
#include"RHICommandList.h"
#include"DescriptorLayout.h"
#include"SceneManager.h"
#include"Camera.h"
#include"UI.h"

#include"RenderPass.h"
#include"TestPass.h"

#include<cstring>
#include<vector>

namespace Render {
	struct Renderer::Impl {

		explicit Impl() = default;
		~Impl();

		RHI::RHIDevice* device = nullptr;

		RHI::BufferHandle vertexBuffer{};
		RHI::BufferHandle indexBuffer{};

		std::vector<RHI::BufferHandle> uniformBuffers;
		std::vector<void*> uniformBuffersMapped;

		RHI::SamplerHandle sampler{};
		RHI::BufferHandle materialBuffer{};

		std::vector<RHI::TextureHandle> depthTextures;

		std::vector<std::unique_ptr<RenderPass>> passes;

		std::uint64_t sceneVersion = 0;

		bool swapchainDirty = false;

		void rebuildGeometry(const Scene::SceneManager& scene);
	};
	Renderer::Impl::~Impl()
	{

	}
	void Renderer::Impl::rebuildGeometry(const Scene::SceneManager& scene)
	{

		WJ_LOG_INFO("rebuild g: {}", sceneVersion);

		if (vertexBuffer.isValid()) device->destroy(vertexBuffer);
		if (indexBuffer.isValid()) device->destroy(indexBuffer);

		auto stagingVertex = device->createBuffer({
			.size = scene.getVertexSize(),
			.usage = RHI::BufferUsage::TransferSrc,
			.property = RHI::MemoryProperty::HostVisible
			}, scene.getVertexData());
		auto stagingIndex = device->createBuffer({
			.size = scene.getIndexSize(),
			.usage = RHI::BufferUsage::TransferSrc,
			.property = RHI::MemoryProperty::HostVisible
			}, scene.getIndexData());

		vertexBuffer = device->createBuffer({
			.size = scene.getVertexSize(),
			.usage = RHI::BufferUsage::TransferDst | RHI::BufferUsage::VertexBuffer,
			.property = RHI::MemoryProperty::DeviceLocal
			});
		indexBuffer = device->createBuffer({
			.size = scene.getIndexSize(),
			.usage = RHI::BufferUsage::IndexBuffer | RHI::BufferUsage::TransferDst,
			.property = RHI::MemoryProperty::DeviceLocal
			});
		device->uploadBuffer(stagingVertex, vertexBuffer, scene.getVertexSize());
		device->uploadBuffer(stagingIndex, indexBuffer, scene.getIndexSize());
		device->destroy(stagingVertex);
		device->destroy(stagingIndex);
	}

	Renderer::Renderer(RHI::RHIDevice& device, Scene::SceneManager& scene)
		:m_impl(std::make_unique<Impl>())
	{
		WJ_LOG_INFO("create renderer");
		m_impl->device = &device;

		m_impl->rebuildGeometry(scene);
		m_impl->sceneVersion = scene.getVersion();

		WJ_LOG_DEBUG("uniform buffer size: {}", sizeof(UniformBuffer));

		m_impl->uniformBuffers.resize(RHI::MAX_FRAMES_IN_FLIGHT);
		m_impl->uniformBuffersMapped.resize(RHI::MAX_FRAMES_IN_FLIGHT, nullptr);
		for (std::size_t i = 0;i < RHI::MAX_FRAMES_IN_FLIGHT;++i)
		{
			m_impl->uniformBuffers[i] = device.createBuffer({
				.size = sizeof(UniformBuffer),
				.usage = RHI::BufferUsage::UniformBuffer,
				.property = RHI::MemoryProperty::HostVisible,
				.debugName = "uniformBuffer"
				});
			m_impl->uniformBuffersMapped[i] = device.map(m_impl->uniformBuffers[i]);
		}
		device.writeFrameDescriptorSet(m_impl->uniformBuffers);

		m_impl->sampler = device.createSampler({});

		const auto& textures = scene.getTextures();
		std::vector<RHI::TextureHandle> gTextures;
		gTextures.reserve(textures.size());
		for (const auto& texture : textures)
		{
			WJ_LOG_INFO("texture width: {},texture height: {},texture name: {}", texture.width, texture.height, texture.name);

			RHI::TextureResource gTexture{};
			gTexture.extent = { texture.width,texture.height };
			if (!texture.isSrgb)
			{
				gTexture.format = RHI::Format::R8G8B8A8_UNorm;
			}
			gTexture.usage = RHI::TextureUsage::Sampled | RHI::TextureUsage::TransferDst;
			auto textureHandle = device.createTexture(gTexture);
			device.uploadTexture(textureHandle, texture.texData.data(), texture.width * texture.height * 4);
			gTextures.push_back(textureHandle);
		}

		const auto& materials = scene.getMaterials();
		const std::uint64_t materialSize = static_cast<std::uint64_t>(materials.size() * sizeof(materials[0]));

		auto stagingMaterial = device.createBuffer({
			.size = materialSize,
			.usage = RHI::BufferUsage::TransferSrc,
			.property = RHI::MemoryProperty::HostVisible,
			.debugName = "stagingMatBuffer"
			}, materials.data());
		m_impl->materialBuffer = device.createBuffer({
			.size = materialSize,
			.usage = RHI::BufferUsage::TransferDst | RHI::BufferUsage::StorageBuffer,
			.property = RHI::MemoryProperty::DeviceLocal,
			.debugName = "gMaterial"
			});
		device.uploadBuffer(stagingMaterial, m_impl->materialBuffer, materialSize);
		device.destroy(stagingMaterial);

		if (!device.writeBindlessDescriptorSet(gTextures, m_impl->sampler, m_impl->materialBuffer))
		{
			WJ_LOG_ERROR("write texture descriptor failed");
		}

		const RHI::Extent2D extent = device.getBackBufferExtent();
		m_impl->depthTextures.resize(RHI::MAX_FRAMES_IN_FLIGHT);
		for (std::uint32_t i = 0;i < RHI::MAX_FRAMES_IN_FLIGHT;++i)
		{
			RHI::TextureResource depthTexture{};
			depthTexture.usage = RHI::TextureUsage::DepthAttachment;
			depthTexture.format = RHI::Format::D32_SFloat;
			depthTexture.aspect = RHI::AspectFlags::Depth;
			depthTexture.extent = extent;
			m_impl->depthTextures[i] = device.createTexture(depthTexture);
		}

		WJ_LOG_DEBUG("material size: {}", sizeof(Material));

		m_impl->passes.push_back(std::make_unique<TestPass>(device, scene, m_impl->vertexBuffer, m_impl->indexBuffer));
		for (const auto& pass : m_impl->passes)
		{
			pass->resize(extent.width, extent.height);
		}
	}
	Renderer::~Renderer()
	{
		WJ_LOG_INFO("destroy renderer");
	}

	bool Renderer::getSwapchainDirty() const
	{
		return m_impl->swapchainDirty;
	}
	void Renderer::resize(std::uint32_t width, std::uint32_t height)
	{
		m_impl->device->resize(width, height);
		const RHI::Extent2D extent = m_impl->device->getBackBufferExtent();

		for (auto& depthTexture : m_impl->depthTextures)
		{
			m_impl->device->destroy(depthTexture);
			RHI::TextureResource depthRes{};
			depthRes.usage = RHI::TextureUsage::DepthAttachment;
			depthRes.format = RHI::Format::D32_SFloat;
			depthRes.aspect = RHI::AspectFlags::Depth;
			depthRes.extent = extent;
			depthTexture = m_impl->device->createTexture(depthRes);
		}

		for (const auto& pass : m_impl->passes)
		{
			if (pass != nullptr)
			{
				pass->resize(extent.width, extent.height);
			}
		}
		m_impl->swapchainDirty = false;
	}
	void Renderer::render(const Scene::SceneManager& scene, const Scene::Camera& camera,UI::UI& ui)
	{
		if (scene.getVersion() != m_impl->sceneVersion)
		{
			m_impl->sceneVersion = scene.getVersion();
			m_impl->rebuildGeometry(scene);
			for (const auto& pass : m_impl->passes)
			{
				if (pass != nullptr)
				{
					pass->updateGeometry(m_impl->vertexBuffer, m_impl->indexBuffer);
				}
			}
		}

		auto frame = m_impl->device->beginFrame();
		if (!frame)
		{
			m_impl->swapchainDirty = true;
			return;
		}
		if (frame->acquireResult == RHI::RHIResult::Suboptimal)
		{
			m_impl->swapchainDirty = true;
		}
		else if(frame->acquireResult == RHI::RHIResult::Error)
		{
			WJ_LOG_FATAL("acquire error");
		}

		const auto& ubo = camera.getUniformbuffer();
		memcpy(m_impl->uniformBuffersMapped[frame->frameIndex], &ubo, sizeof(UniformBuffer));

		const RHI::Area2D renderArea{ {0,0}, frame->extent };
		const auto depthTexture = m_impl->depthTextures[frame->frameIndex];

		RHI::MemoryBarrier colorToAttachment{};
		colorToAttachment.srcLayout = RHI::ImageLayout::Undefined;
		colorToAttachment.dstLayout = RHI::ImageLayout::ColorAttachmentOptimal;
		colorToAttachment.srcPipelineStage = RHI::PipelineStage::ColorAttachmentOutput;
		colorToAttachment.dstPipelineStage = RHI::PipelineStage::ColorAttachmentOutput;
		colorToAttachment.dstAccessMask = RHI::AccessMask::ColorAttachmentWrite;

		RHI::MemoryBarrier depthToAttachment{};
		depthToAttachment.srcLayout = RHI::ImageLayout::Undefined;
		depthToAttachment.dstLayout = RHI::ImageLayout::DepthAttachmentOptimal;
		depthToAttachment.dstPipelineStage = RHI::PipelineStage::EarlyFragmentTests;
		depthToAttachment.dstAccessMask = RHI::AccessMask::DepthStencilAttachmentWrite;
		depthToAttachment.subresourceRange.aspectMask = RHI::AspectFlags::Depth;

		frame->commandList->transitionImageLayout(frame->backBuffer, colorToAttachment);
		frame->commandList->transitionImageLayout(depthTexture, depthToAttachment);

		frame->commandList->beginRendering(frame->backBuffer, renderArea, depthTexture);
		for (const auto& pass : m_impl->passes)
		{
			if (pass != nullptr)
			{
				pass->execute(*frame->commandList, frame->frameIndex, scene);
			}
		}
		ui.renderUI(frame->frameIndex);

		frame->commandList->endRendering();

		RHI::MemoryBarrier colorToPresent{};
		colorToPresent.srcLayout = RHI::ImageLayout::ColorAttachmentOptimal;
		colorToPresent.dstLayout = RHI::ImageLayout::PresentSrc;
		colorToPresent.srcPipelineStage = RHI::PipelineStage::ColorAttachmentOutput;
		colorToPresent.dstPipelineStage = RHI::PipelineStage::ColorAttachmentOutput;
		colorToPresent.srcAccessMask = RHI::AccessMask::ColorAttachmentWrite;

		frame->commandList->transitionImageLayout(frame->backBuffer, colorToPresent);

		const auto presentResult = m_impl->device->endFrame();

		if (presentResult == RHI::RHIResult::Error)
		{
			WJ_LOG_FATAL("present error");
		}
		else if (presentResult == RHI::RHIResult::OutOfDate || presentResult == RHI::RHIResult::Suboptimal)
		{
			m_impl->swapchainDirty = true;
		}
	}
}
