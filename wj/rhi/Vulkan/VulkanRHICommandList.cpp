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

	void VulkanRHICommandList::beginRendering(const RenderingInfo& info)
	{
		VkRenderingAttachmentInfo colorAttachments[RenderingInfo::MaxColorAttachments]{};
		std::uint32_t colorCount = 0;
		for (std::uint32_t i = 0; i < info.colorCount && i < RenderingInfo::MaxColorAttachments; ++i)
		{
			const auto& color = info.colors[i];
			if (!m_impl->resources->isTextureValid(color.texture))
			{
				WJ_LOG_ERROR("begin rendering: color attachment invalid");
				continue;
			}
			auto& attachment = colorAttachments[colorCount++];
			attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
			attachment.imageView = m_impl->resources->getTextureView(color.texture);
			attachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			attachment.loadOp = userToVK(color.loadOp);
			attachment.storeOp = userToVK(color.storeOp);
			attachment.clearValue.color.float32[0] = color.clearValue.color[0];
			attachment.clearValue.color.float32[1] = color.clearValue.color[1];
			attachment.clearValue.color.float32[2] = color.clearValue.color[2];
			attachment.clearValue.color.float32[3] = color.clearValue.color[3];
		}

		VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
		const bool hasDepth = m_impl->resources->isTextureValid(info.depth.texture);
		if (hasDepth)
		{
			depthAttachment.imageView = m_impl->resources->getTextureView(info.depth.texture);
			depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
			depthAttachment.loadOp = userToVK(info.depth.loadOp);
			depthAttachment.storeOp = userToVK(info.depth.storeOp);
			depthAttachment.clearValue.depthStencil.depth = info.depth.clearDepth;
			depthAttachment.clearValue.depthStencil.stencil = info.depth.clearStencil;
		}

		VkRenderingInfo renderingInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
		renderingInfo.renderArea.offset = { info.renderArea.offset.x, info.renderArea.offset.y };
		renderingInfo.renderArea.extent = { info.renderArea.extent.width, info.renderArea.extent.height };
		renderingInfo.layerCount = 1;
		renderingInfo.colorAttachmentCount = colorCount;
		renderingInfo.pColorAttachments = colorCount > 0 ? colorAttachments : nullptr;
		renderingInfo.pDepthAttachment = hasDepth ? &depthAttachment : nullptr;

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
	void VulkanRHICommandList::pushConstants(const void* pushConstant,ShaderStageFlags stage,std::uint32_t offset,std::uint32_t size)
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

	void VulkanRHICommandList::barrier(const TextureBarrier* textures, std::uint32_t textureCount,
		const BufferBarrier* buffers, std::uint32_t bufferCount)
	{
		std::vector<VkImageMemoryBarrier2> imageBarriers;
		imageBarriers.reserve(textureCount);
		for (std::uint32_t i = 0; i < textureCount; ++i)
		{
			const auto& textureBarrier = textures[i];
			if (!m_impl->resources->isTextureValid(textureBarrier.texture))
			{
				WJ_LOG_ERROR("barrier: texture invalid");
				continue;
			}
			VkImageMemoryBarrier2 vkBarrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
			vkBarrier.srcStageMask = userToVKPipelineStage(textureBarrier.before);
			vkBarrier.dstStageMask = userToVKPipelineStage(textureBarrier.after);
			vkBarrier.srcAccessMask = userToVKAccessMask(textureBarrier.before);
			vkBarrier.dstAccessMask = userToVKAccessMask(textureBarrier.after);
			vkBarrier.oldLayout = userToVKImageLayout(textureBarrier.before);
			vkBarrier.newLayout = userToVKImageLayout(textureBarrier.after);
			vkBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			vkBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			vkBarrier.image = m_impl->resources->getTexture(textureBarrier.texture);
			vkBarrier.subresourceRange.aspectMask = userToVK(m_impl->resources->getTextureResource(textureBarrier.texture).aspect);
			vkBarrier.subresourceRange.baseMipLevel = textureBarrier.range.baseMip;
			vkBarrier.subresourceRange.levelCount = textureBarrier.range.mipCount;
			vkBarrier.subresourceRange.baseArrayLayer = textureBarrier.range.baseLayer;
			vkBarrier.subresourceRange.layerCount = textureBarrier.range.layerCount;
			imageBarriers.push_back(vkBarrier);
		}

		std::vector<VkBufferMemoryBarrier2> bufferBarriers;
		bufferBarriers.reserve(bufferCount);
		for (std::uint32_t i = 0; i < bufferCount; ++i)
		{
			const auto& bufferBarrier = buffers[i];
			if (!m_impl->resources->isBufferValid(bufferBarrier.buffer))
			{
				WJ_LOG_ERROR("barrier: buffer invalid");
				continue;
			}
			VkBufferMemoryBarrier2 vkBarrier{ VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2 };
			vkBarrier.srcStageMask = userToVKPipelineStage(bufferBarrier.before);
			vkBarrier.dstStageMask = userToVKPipelineStage(bufferBarrier.after);
			vkBarrier.srcAccessMask = userToVKAccessMask(bufferBarrier.before);
			vkBarrier.dstAccessMask = userToVKAccessMask(bufferBarrier.after);
			vkBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			vkBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			vkBarrier.buffer = m_impl->resources->getBuffer(bufferBarrier.buffer);
			vkBarrier.offset = 0;
			vkBarrier.size = VK_WHOLE_SIZE;
			bufferBarriers.push_back(vkBarrier);
		}

		if (imageBarriers.empty() && bufferBarriers.empty())
		{
			return;
		}

		VkDependencyInfo dependencyInfo{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
		dependencyInfo.imageMemoryBarrierCount = static_cast<std::uint32_t>(imageBarriers.size());
		dependencyInfo.pImageMemoryBarriers = imageBarriers.data();
		dependencyInfo.bufferMemoryBarrierCount = static_cast<std::uint32_t>(bufferBarriers.size());
		dependencyInfo.pBufferMemoryBarriers = bufferBarriers.data();

		vkCmdPipelineBarrier2(m_impl->commandBuffer, &dependencyInfo);
	}

	VkCommandBuffer VulkanRHICommandList::getCommandBuffer()
	{
		return m_impl->commandBuffer;
	}
}
