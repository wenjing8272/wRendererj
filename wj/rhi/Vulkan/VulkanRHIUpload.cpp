#include"VulkanRHIUpload.h"
#include"VulkanRHICommon.hpp"
#include"VulkanRHIResourcesPool.h"

#include<Logger.h>

#include<cstring>
#include<stdexcept>

namespace RHI::Vulkan {
	namespace {
		void recordImageTransition(
			VkCommandBuffer commandBuffer,
			VkImage image,
			const VkImageSubresourceRange& range,
			VkImageLayout oldLayout,
			VkImageLayout newLayout,
			VkPipelineStageFlags2 srcStage,
			VkAccessFlags2 srcAccess,
			VkPipelineStageFlags2 dstStage,
			VkAccessFlags2 dstAccess)
		{
			VkImageMemoryBarrier2 barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
			barrier.srcStageMask = srcStage;
			barrier.srcAccessMask = srcAccess;
			barrier.dstStageMask = dstStage;
			barrier.dstAccessMask = dstAccess;
			barrier.oldLayout = oldLayout;
			barrier.newLayout = newLayout;
			barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.image = image;
			barrier.subresourceRange = range;

			VkDependencyInfo dependencyInfo{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
			dependencyInfo.imageMemoryBarrierCount = 1;
			dependencyInfo.pImageMemoryBarriers = &barrier;

			vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
		}
	}

	VulkanRHIUpload::VulkanRHIUpload(VkDevice device,VkCommandPool transferPool,VkQueue transferQueue,VulkanRHIResourcesPool& inResourcesPool):
	m_device(device),m_transferPool(transferPool),m_transferQueue(transferQueue),resourcesPool(&inResourcesPool)
	{
		VkCommandBufferAllocateInfo transferCommandInfo{};
		transferCommandInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		transferCommandInfo.commandBufferCount = 1;
		transferCommandInfo.commandPool = m_transferPool;
		transferCommandInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

		if(vkAllocateCommandBuffers(m_device, &transferCommandInfo, &m_transferCommandBuffer) != VK_SUCCESS)
		{
			WJ_LOG_FATAL("Failed to allocate command buffer");
		}
		DebugName::set(m_transferCommandBuffer,"transferCommandBuffer");
	}
	VulkanRHIUpload::~VulkanRHIUpload() = default;

	/*
	 @param srcBuffer host visible buffer
	 @param dstBuffer device local buffer
	 @param bufferSize data size
	*/
	void VulkanRHIUpload::uploadBuffer(BufferHandle srcBuffer, BufferHandle dstBuffer, VkDeviceSize bufferSize)
	{
		if (!resourcesPool->isBufferValid(srcBuffer) || !resourcesPool->isBufferValid(dstBuffer))
		{
			WJ_LOG_FATAL("src or dst buffer no valid");
		}
		// With VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT set, command buffers allocated from this pool can be reset
 		// individually. Before a command buffer is reused, it must be reset.
		if(vkResetCommandBuffer(m_transferCommandBuffer,0) != VK_SUCCESS)
		{

		}

		//Configure begin info
		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

		//record command transition data of srcBuffer to dstBuffer
		vkBeginCommandBuffer(m_transferCommandBuffer, &beginInfo);
		const auto bufferCopy = VkBufferCopy(0, 0, bufferSize);
		vkCmdCopyBuffer(m_transferCommandBuffer, resourcesPool->getBuffer(srcBuffer), resourcesPool->getBuffer(dstBuffer), 1,&bufferCopy);
		vkEndCommandBuffer(m_transferCommandBuffer);

		//Configure submit info
		VkCommandBufferSubmitInfo commandInfo{};
		commandInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
		commandInfo.commandBuffer = m_transferCommandBuffer;
		VkSubmitInfo2 submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
		submitInfo.commandBufferInfoCount = 1;
		submitInfo.pCommandBufferInfos = &commandInfo;

		//Submit transition command
		if(vkQueueSubmit2(m_transferQueue, 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS)
		{
			WJ_LOG_FATAL("Failed to upload resources");
		}
		vkQueueWaitIdle(m_transferQueue);
	}

	void VulkanRHIUpload::updateBuffer(BufferHandle handle, const void* data, VkDeviceSize size)
	{
		if (!resourcesPool->isBufferValid(handle))
		{
			WJ_LOG_FATAL("updateBuffer: invalid buffer handle");
		}
		if (!resourcesPool->isBufferHostVisible(handle))
		{
			WJ_LOG_FATAL("updateBuffer: buffer is not host visible");
		}
		if (data == nullptr)
		{
			WJ_LOG_FATAL("updateBuffer: null data");
		}
		if (size != resourcesPool->getBufferSize(handle))
		{
			WJ_LOG_FATAL("updateBuffer: size mismatch, buffer = {}, data = {}", resourcesPool->getBufferSize(handle), size);
		}
		memcpy(resourcesPool->getMapped(handle), data, size);
	}

	void VulkanRHIUpload::uploadTexture(TextureHandle handle, const void* data, std::uint64_t size,
		std::uint32_t, std::uint32_t)
	{
		BufferResource staging{};
		staging.size = size;
		staging.usage = BufferUsage::TransferSrc;
		staging.property = MemoryProperty::HostVisible;
		staging.debugName = "textureStaging";
		BufferHandle stagingHandle = resourcesPool->createBuffer(staging);
		if (!stagingHandle.isValid())
		{
			WJ_LOG_ERROR("Failed to create texture staging buffer");
			return;
		}
		updateBuffer(stagingHandle, data, size);
		copyBufferToImage(stagingHandle, handle, resourcesPool->getTextureResource(handle));
		// The upload already blocked on the transfer queue, so the staging buffer can be retired immediately
		resourcesPool->destroyBuffer(stagingHandle, 0);
	}

	bool VulkanRHIUpload::copyBufferToImage(BufferHandle buffer, TextureHandle textureHandle, const TextureResource& texture)
	{
		if (resourcesPool == nullptr)
		{
			return false;
		}

		if (!resourcesPool->isBufferValid(buffer) || !resourcesPool->isTextureValid(textureHandle))
		{
			return false;
		}
		// This upload path only supports a single mip: the buffer has no per-mip offsets, so multiple mips would mark unwritten layers as sampleable.
		if (texture.numMip != 1)
		{
			WJ_LOG_FATAL("copyBufferToImage: only single-mip uploads are supported (numMip = {})", texture.numMip);
		}
		if (vkResetCommandBuffer(m_transferCommandBuffer,{}) != VK_SUCCESS)
		{
			return false;
		}
		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

		vkBeginCommandBuffer(m_transferCommandBuffer, &beginInfo);

		const VkImage image = resourcesPool->getTexture(textureHandle);
		const VkImageSubresourceRange range{
			.aspectMask = userToVK(texture.aspect),
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = texture.numLayer
		};

		//Layout transition image from VK_IMAGE_LAYOUT_UNDEFINED to VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
		recordImageTransition(
			m_transferCommandBuffer, image, range,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
			VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);

		VkBufferImageCopy imageCopyInfo{
			.bufferOffset = texture.bufferOffset,
			.bufferRowLength = 0,
			.bufferImageHeight = 0,
			.imageSubresource = {.aspectMask = range.aspectMask,.mipLevel = 0,.baseArrayLayer = 0,.layerCount = texture.numLayer},
			.imageOffset = {0,0,0},
			.imageExtent = {texture.extent.width,texture.extent.height,1}
		};
		vkCmdCopyBufferToImage(
			m_transferCommandBuffer,
			resourcesPool->getBuffer(buffer),
			image,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			1,
			&imageCopyInfo
		);

		//Layout transition image from VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL to VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		/*
		* @param1 command buffer
		* @param2 image
		* @param3 range
		* @param4 src image layout
		* @param5 dst image layout
		*/
		recordImageTransition(
			m_transferCommandBuffer, image, range,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
			VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_NONE);

		vkEndCommandBuffer(m_transferCommandBuffer);

		//Configure submit info
		VkCommandBufferSubmitInfo commandInfo{};
		commandInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
		commandInfo.commandBuffer = m_transferCommandBuffer;
		VkSubmitInfo2 submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
		submitInfo.commandBufferInfoCount = 1;
		submitInfo.pCommandBufferInfos = &commandInfo;

		//Submit transition command
		if (vkQueueSubmit2(m_transferQueue, 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS)
		{
			return false;
		}
		vkQueueWaitIdle(m_transferQueue);

		return true;
	}
}
