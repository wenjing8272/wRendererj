#include"CommandList.h"
#include"ResourcesPool.h"
#include"PipelineCache.h"

#include<Logger.h>

#include<stdexcept>

namespace RHI::Vulkan {
	CommandList::CommandList(VkDevice device, std::uint32_t graphicsQueueFamily, VkCommandBuffer commandBuffer,
							 ResourcesPool& resources, PipelineCache& pipelineCaches):
	m_device(device),
	m_graphicsQueueFamily(graphicsQueueFamily),
	m_commandBuffer(commandBuffer),
	m_resources(&resources),
	m_pipelineCache(&pipelineCaches)
	{
	}
	void CommandList::begin()
	{
		vkResetCommandBuffer(m_commandBuffer, 0);
		VkCommandBufferBeginInfo commandBufferBeginInfo{};
		commandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		vkBeginCommandBuffer(m_commandBuffer, &commandBufferBeginInfo);
	}
	void CommandList::beginRendering(VkImage image, VkImageView imageView, Area2D renderArea,TextureHandle depthTexture)
	{
		transitionImage(image, { VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
						 VK_ACCESS_NONE, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
						 VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT });

		transitionImage(m_resources->getTexture(depthTexture), {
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

		if (!m_resources->isTextureValid(depthTexture))
		{
			WJ_LOG_ERROR("depth texture no has valid");
		}
		VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
		depthAttachment.clearValue = clearDepth;
		depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
		depthAttachment.imageView = m_resources->getTextureView(depthTexture);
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

		vkCmdBeginRendering(m_commandBuffer, &renderingInfo);
	}
	void CommandList::bindPipeline(PipelineHandle pipelineHandle)
	{
		if (!m_pipelineCache->pipelineIsValid(pipelineHandle))
		{
			WJ_LOG_FATAL("pipeline no valid");
		}
		vkCmdBindPipeline(m_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
			m_pipelineCache->getPipeline(pipelineHandle));
	}
	void CommandList::bindDescriptorSet(std::uint32_t frameIndex)
	{
		const auto frameSet = m_resources->getFrameSet(frameIndex);
		const auto bindlessSet = m_resources->getBindlessSet();
		VkDescriptorSet sets[2] = { frameSet,bindlessSet };
		vkCmdBindDescriptorSets(m_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineCache->getPipelineLayout(), 0, 2, sets, 0, nullptr);
	}
	void CommandList::setViewport(Viewport viewport)
	{
		VkViewport vkViewport{ viewport.x, viewport.y, viewport.width, viewport.height,
			viewport.minDepth, viewport.maxDepth };
		vkCmdSetViewport(m_commandBuffer, 0, 1, &vkViewport);
	}
	void CommandList::setScissor(Area2D area)
	{
		VkRect2D rect{ { area.offset.x, area.offset.y }, { area.extent.width, area.extent.height } };
		vkCmdSetScissor(m_commandBuffer, 0, 1, &rect);
	}
	void CommandList::bindVertexBuffer(BufferHandle bufferHandle)
	{
		if (!m_resources->isBufferValid(bufferHandle))
		{
			WJ_LOG_FATAL("vertex buffer no valid");
		}
		VkBuffer buffer = m_resources->getBuffer(bufferHandle);
		VkDeviceSize offset = 0;
		vkCmdBindVertexBuffers(m_commandBuffer, 0, 1, &buffer,&offset);
	}
	void CommandList::bindIndexBuffer(BufferHandle bufferHandle)
	{
		if (!m_resources->isBufferValid(bufferHandle))
		{
			WJ_LOG_FATAL("index buffer no valid");
		}
		VkBuffer buffer = m_resources->getBuffer(bufferHandle);
		VkDeviceSize offset = 0;
		vkCmdBindIndexBuffer(m_commandBuffer, buffer, offset, VK_INDEX_TYPE_UINT32);
	}
	void CommandList::draw(std::uint32_t vertexCount,std::uint32_t instanceCount,std::uint32_t firstVertex,std::uint32_t firstInstance)
	{
		vkCmdDraw(m_commandBuffer, vertexCount,instanceCount,firstVertex,firstInstance);
	}
	void CommandList::drawIndex(std::uint32_t indexCount,std::uint32_t instanceCount,std::uint32_t firstIndex,std::uint32_t vertexOffset,std::uint32_t firstInstance)
	{
		vkCmdDrawIndexed(m_commandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
	}
	void CommandList::beginRendering(TextureHandle colorTexture, Area2D renderArea, TextureHandle depthTexture)
	{
		beginRendering(m_resources->getTexture(colorTexture), m_resources->getTextureView(colorTexture),
			renderArea, depthTexture);
	}
	void CommandList::endRendering(VkImage image)
	{
		vkCmdEndRendering(m_commandBuffer);

		transitionImage(image, { VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
						 VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_NONE,
						 VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_NONE });
	}
	void CommandList::endRendering(TextureHandle colorTexture)
	{
		endRendering(m_resources->getTexture(colorTexture));
	}
	VkCommandBuffer CommandList::end()
	{
		vkEndCommandBuffer(m_commandBuffer);
		return m_commandBuffer;
	}
	void CommandList::transitionImage(VkImage image, const transitionInformation& transInfo)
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

		vkCmdPipelineBarrier2(m_commandBuffer, &dependencyInfo);
	}
}
