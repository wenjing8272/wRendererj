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
		if (!m_impl->resources->isTextureValid(colorTexture) || !m_impl->resources->isTextureValid(depthTexture))
		{
			WJ_LOG_ERROR("begin rendering: texture no valid");
			return;
		}

		VkClearValue clearColor = { 0.529f, 0.808f, 0.922f, 1.0f };
		VkClearValue clearDepth = { 1.0f,0 };

		VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
		depthAttachment.clearValue = clearDepth;
		depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
		depthAttachment.imageView = m_impl->resources->getTextureView(depthTexture);
		depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

		VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
		colorAttachment.clearValue = clearColor;
		colorAttachment.imageView = m_impl->resources->getTextureView(colorTexture);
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

	void VulkanRHICommandList::endRendering()
	{
		vkCmdEndRendering(m_impl->commandBuffer);
	}

	void VulkanRHICommandList::transitionImageLayout(TextureHandle handle, MemoryBarrier barrier)
	{
		if (!m_impl->resources->isTextureValid(handle))
		{
			WJ_LOG_ERROR("transition image layout: image resources no vaild");
			return;
		}

		const auto toQueueFamilyIndex = [this](QueueFamily family)->std::uint32_t
		{
			if (family == QueueFamily::None)return VK_QUEUE_FAMILY_IGNORED;
			if (family == QueueFamily::Graphics)return m_impl->graphicsQueueFamily;
			WJ_LOG_ERROR("transition image layout: unsupported queue family");
			return VK_QUEUE_FAMILY_IGNORED;
		};

		VkImageMemoryBarrier2 vkBarrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
		vkBarrier.srcStageMask = userToVK(barrier.srcPipelineStage);
		vkBarrier.dstStageMask = userToVK(barrier.dstPipelineStage);
		vkBarrier.srcAccessMask = userToVK(barrier.srcAccessMask);
		vkBarrier.dstAccessMask = userToVK(barrier.dstAccessMask);
		vkBarrier.oldLayout = userToVK(barrier.srcLayout);
		vkBarrier.newLayout = userToVK(barrier.dstLayout);
		vkBarrier.srcQueueFamilyIndex = toQueueFamilyIndex(barrier.srcQueueFamily);
		vkBarrier.dstQueueFamilyIndex = toQueueFamilyIndex(barrier.dstQueueFamily);
		vkBarrier.image = m_impl->resources->getTexture(handle);
		vkBarrier.subresourceRange.aspectMask = userToVK(barrier.subresourceRange.aspectMask);
		vkBarrier.subresourceRange.baseMipLevel = barrier.subresourceRange.baseMipLevel;
		vkBarrier.subresourceRange.levelCount = barrier.subresourceRange.levelCount;
		vkBarrier.subresourceRange.baseArrayLayer = barrier.subresourceRange.baseArrayLayer;
		vkBarrier.subresourceRange.layerCount = barrier.subresourceRange.layerCount;

		VkDependencyInfo dependencyInfo{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
		dependencyInfo.imageMemoryBarrierCount = 1;
		dependencyInfo.pImageMemoryBarriers = &vkBarrier;

		vkCmdPipelineBarrier2(m_impl->commandBuffer, &dependencyInfo);
	}

	VkCommandBuffer VulkanRHICommandList::getCommandBuffer()
	{
		return m_impl->commandBuffer;
	}
}
