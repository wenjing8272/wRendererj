#include"VulkanRHICommandList.h"

#include"Logger.h"

#include"VulkanRHIResourcesPool.h"
#include"VulkanRHIPipelineCache.h"
#include"VulkanRHICommon.hpp"

#include<stdexcept>

namespace RHI::Vulkan {
	struct VulkanRHICommandList::Impl {
		VkDevice device{ VK_NULL_HANDLE };
		std::uint32_t graphicsQueueFamily{ 0 };

		VkCommandBuffer commandBuffer{ VK_NULL_HANDLE };
		VulkanRHIResourcesPool* resources{ nullptr };
		VulkanRHIPipelineCache* pipelineCache{ nullptr };
	};

	VulkanRHICommandList::~VulkanRHICommandList()
	{
		WJ_LOG_INFO("destroy vulkan rhi command list");
	}

	VulkanRHICommandList::VulkanRHICommandList(
		VkDevice device,
		std::uint32_t graphicsQueueFamily,
		VkCommandBuffer commandBuffer,
		VulkanRHIResourcesPool& resources,
		VulkanRHIPipelineCache& pipelineCaches
	):m_impl(std::make_unique<Impl>())
	{
		m_impl->commandBuffer = commandBuffer;
		m_impl->resources = &resources;
		m_impl->device = device;
		m_impl->graphicsQueueFamily = graphicsQueueFamily;
		m_impl->pipelineCache = &pipelineCaches;

		WJ_LOG_INFO("create command list");
	}

	void VulkanRHICommandList::begin()
	{
		vkResetCommandBuffer(m_impl->commandBuffer, 0);
		VkCommandBufferBeginInfo commandBufferBeginInfo{};
		commandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		vkBeginCommandBuffer(m_impl->commandBuffer, &commandBufferBeginInfo);
	}

	VkCommandBuffer VulkanRHICommandList::end()
	{
		vkEndCommandBuffer(m_impl->commandBuffer);
		return m_impl->commandBuffer;
	}

	void VulkanRHICommandList::beginRendering(TextureHandle colorTexture, Area2D renderArea, TextureHandle depthTexture)
	{
		beginRendering(m_impl->resources->getTexture(colorTexture), m_impl->resources->getTextureView(colorTexture),
			renderArea, depthTexture);
	}

	void VulkanRHICommandList::beginRendering(VkImage image, VkImageView imageView, Area2D renderArea, TextureHandle depthTexture)
	{
		transitionImage(image, { VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
						 VK_ACCESS_NONE, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
						 VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT });

		transitionImage(m_impl->resources->getTexture(depthTexture), {
			.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
			.newLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
			.srcAccessMask = VK_ACCESS_NONE,
			.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			.srcPipelineMask = VK_PIPELINE_STAGE_2_NONE,
			.dstPipelineMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,
			.accessFlags = VK_IMAGE_ASPECT_DEPTH_BIT
			});

		VkClearValue clearColor = { 0.529f, 0.808f, 0.922f, 1.0f };
		VkClearValue clearDepth = { 1.0f,0 };

		if (!m_impl->resources->isTextureValid(depthTexture))
		{
			WJ_LOG_ERROR("depth texture no has valid");
		}
		VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
		depthAttachment.clearValue = clearDepth;
		depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
		depthAttachment.imageView = m_impl->resources->getTextureView(depthTexture);
		depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

		VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
		colorAttachment.clearValue = clearColor;
		colorAttachment.imageView = imageView;
		colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

		VkRenderingInfo renderingInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
		renderingInfo.renderArea.offset = { renderArea.offset.x, renderArea.offset.y };
		renderingInfo.renderArea.extent = { renderArea.extent.width, renderArea.extent.height };
		renderingInfo.layerCount = 1;
		renderingInfo.colorAttachmentCount = 1;
		renderingInfo.pColorAttachments = &colorAttachment;
		renderingInfo.pDepthAttachment = &depthAttachment;

		vkCmdBeginRendering(m_impl->commandBuffer, &renderingInfo);
	}

	void VulkanRHICommandList::bindPipeline(PipelineHandle pipelineHandle)
	{
		if (!m_impl->pipelineCache->pipelineIsValid(pipelineHandle))
		{
			WJ_LOG_FATAL("pipeline no valid");
		}
		vkCmdBindPipeline(m_impl->commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
			m_impl->pipelineCache->getPipeline(pipelineHandle));
	}

	void VulkanRHICommandList::bindDescriptorSet(std::uint32_t frameIndex)
	{
		const auto frameSet = m_impl->resources->getFrameSet(frameIndex);
		const auto bindlessSet = m_impl->resources->getBindlessSet();
		VkDescriptorSet sets[2] = { frameSet,bindlessSet };
		vkCmdBindDescriptorSets(m_impl->commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_impl->pipelineCache->getPipelineLayout(), 0, 2, sets, 0, nullptr);
	}

	void VulkanRHICommandList::setViewport(Viewport viewport)
	{
		VkViewport vkViewport{ viewport.x, viewport.y, viewport.width, viewport.height,
			viewport.minDepth, viewport.maxDepth };
		vkCmdSetViewport(m_impl->commandBuffer, 0, 1, &vkViewport);
	}

	void VulkanRHICommandList::setScissor(Area2D area)
	{
		VkRect2D rect{ { area.offset.x, area.offset.y }, { area.extent.width, area.extent.height } };
		vkCmdSetScissor(m_impl->commandBuffer, 0, 1, &rect);
	}

	void VulkanRHICommandList::bindVertexBuffer(BufferHandle bufferHandle)
	{
		if (!m_impl->resources->isBufferValid(bufferHandle))
		{
			WJ_LOG_FATAL("vertex buffer no valid");
		}
		VkBuffer buffer = m_impl->resources->getBuffer(bufferHandle);
		VkDeviceSize offset = 0;
		vkCmdBindVertexBuffers(m_impl->commandBuffer, 0, 1, &buffer, &offset);
	}

	void VulkanRHICommandList::bindIndexBuffer(BufferHandle bufferHandle)
	{
		if (!m_impl->resources->isBufferValid(bufferHandle))
		{
			WJ_LOG_FATAL("index buffer no valid");
		}
		VkBuffer buffer = m_impl->resources->getBuffer(bufferHandle);
		VkDeviceSize offset = 0;
		vkCmdBindIndexBuffer(m_impl->commandBuffer, buffer, offset, VK_INDEX_TYPE_UINT32);
	}

	void VulkanRHICommandList::draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance)
	{
		vkCmdDraw(m_impl->commandBuffer, vertexCount, instanceCount, firstVertex, firstInstance);
	}
	void VulkanRHICommandList::pushConstants(const void* pushConstant,ShaderStage stage,std::uint32_t offset,std::uint32_t size)
	{
		vkCmdPushConstants(m_impl->commandBuffer, m_impl->pipelineCache->getPipelineLayout(), userToVK(stage), offset, size, pushConstant);
	}
	void VulkanRHICommandList::drawIndex(std::uint32_t indexCount, std::uint32_t instanceCount, std::uint32_t firstIndex, std::uint32_t vertexOffset, std::uint32_t firstInstance)
	{
		vkCmdDrawIndexed(m_impl->commandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
	}

	void VulkanRHICommandList::endRendering(TextureHandle colorTexture)
	{
		endRendering(m_impl->resources->getTexture(colorTexture));
	}

	void VulkanRHICommandList::endRendering(VkImage image)
	{
		vkCmdEndRendering(m_impl->commandBuffer);

		transitionImage(image, { VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
						 VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_NONE,
						 VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_NONE });
	}

	void VulkanRHICommandList::transitionLayout(TextureHandle handle, Layout srcLayout, Layout dstLayout)
	{

	}

	VkCommandBuffer VulkanRHICommandList::getCommandBuffer()
	{
		return m_impl->commandBuffer;
	}

	void VulkanRHICommandList::transitionImage(VkImage image, const VulkanRHITransitionInformation& transInfo)
	{
		VkImageMemoryBarrier2 barrier{};
		barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		barrier.image = image;
		barrier.oldLayout = transInfo.oldLayout;
		barrier.newLayout = transInfo.newLayout;
		barrier.srcAccessMask = transInfo.srcAccessMask;
		barrier.dstAccessMask = transInfo.dstAccessMask;
		barrier.srcStageMask = transInfo.srcPipelineMask;
		barrier.dstStageMask = transInfo.dstPipelineMask;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.subresourceRange.aspectMask = transInfo.accessFlags;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount = 1;
		barrier.subresourceRange.baseMipLevel = 0;
		barrier.subresourceRange.levelCount = 1;

		VkDependencyInfo dependencyInfo{};
		dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		dependencyInfo.imageMemoryBarrierCount = 1;
		dependencyInfo.pImageMemoryBarriers = &barrier;

		vkCmdPipelineBarrier2(m_impl->commandBuffer, &dependencyInfo);
	}
}
