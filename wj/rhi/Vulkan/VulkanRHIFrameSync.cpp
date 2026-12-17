#include"VulkanRHIFrameSync.h"
#include"VulkanRHISwapchain.h"
#include"VulkanRHICommon.hpp"

#include<Logger.h>

#include<stdexcept>

namespace RHI::Vulkan {

	VulkanRHIFrameSync::VulkanRHIFrameSync(VkDevice device,VkQueue graphicsQueue):m_device(device),m_graphicsQueue(graphicsQueue)
	{
		//See VulkanRHIDeviceContext::VulkanRHIDeviceContext
		try
		{
			VkSemaphoreCreateInfo semaphoreInfo{};
			semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

			for (std::uint32_t i = 0;i < MAX_FRAMES_IN_FLIGHT;++i)
			{
				if (vkCreateSemaphore(m_device, &semaphoreInfo, nullptr, &m_imageAvailableSemaphores[i].acquired) != VK_SUCCESS)
				{
					WJ_LOG_FATAL("failed to create image available semaphore");
				}
				DebugName::set(m_imageAvailableSemaphores[i].acquired,"imageAvailableSemaphore");
			}

			VkSemaphoreTypeCreateInfo typeInfo{};
			typeInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
			typeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
			typeInfo.initialValue = 0;

			VkSemaphoreCreateInfo info{};
			info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
			info.pNext = &typeInfo;
			if (vkCreateSemaphore(m_device, &info, nullptr, &m_graphicsSemaphore) != VK_SUCCESS)
			{
				WJ_LOG_FATAL("failed to create timeline semaphore");
			}
			DebugName::set(m_graphicsSemaphore,"graphicsTimeSemaphore");
		}
		catch(...)
		{
			destroy();
			throw;
		}
	}

	VulkanRHIFrameSync::~VulkanRHIFrameSync()
	{
		destroy();
	}

	//Remember to null-check to avoid a double free.
	void VulkanRHIFrameSync::destroy()
	{
		if(!m_imageAvailableSemaphores.empty())
		{
			for (auto& imageAvailable : m_imageAvailableSemaphores)
			{
				if (imageAvailable.acquired != VK_NULL_HANDLE)vkDestroySemaphore(m_device, imageAvailable.acquired, nullptr);
			}
		}
		if (m_graphicsSemaphore != VK_NULL_HANDLE)vkDestroySemaphore(m_device, m_graphicsSemaphore, nullptr);
	}

	std::optional<VulkanRHIFrame> VulkanRHIFrameSync::frameBegin(VulkanRHISwapchain& swapchain)
	{
		auto& slot = m_imageAvailableSemaphores[m_frameIndex];
		// If this frame slot has been used before, wait on its in-flight
		// fence before reusing it.
		if (slot.retire)
		{
			if (!waitTimeline(slot.retire))
			{
				WJ_LOG_FATAL("slot: retire timeout at");
			}
		}
		// Acquire the next swapchain image, signaling the current frame's
		// image-available semaphore.
		// OutOfDate means the swapchain is stale: return std::nullopt so the
		// caller recreates it. Suboptimal / Error are carried in the frame.
		std::uint32_t imageIndex{ 0 };
		const auto result = swapchain.acquire(slot.acquired, imageIndex);
		if (result == RHIResult::OutOfDate)
		{
			return std::nullopt;
		}

		return VulkanRHIFrame{
			.frameIndex = m_frameIndex,
			.imageIndex = imageIndex,
			.signalValue = ++m_timeValue,
			.imageAvailable = slot.acquired,
			.renderFinished = swapchain.renderFinished(imageIndex),
			.acquireResult = result
		};
	}
	RHIResult VulkanRHIFrameSync::frameEnd(const VulkanRHIFrame& frame, VulkanRHISwapchain& swapchain)
	{
		// Waiting on the image-available semaphore ensures the presentation engine has finished using the image.
		VkSemaphoreSubmitInfo waitInfo{};
		waitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
		waitInfo.semaphore = frame.imageAvailable;
		// Wait only at the point where the swapchain really needs to be written;
		// stages before it can execute as usual.
		waitInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

		// Submit the frame's command buffer.
		VkCommandBufferSubmitInfo commandInfo{};
		commandInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
		commandInfo.commandBuffer = frame.commandBuffer;
		// Set up the signal infos: when rendering completes, signal the binary
        // render-finished semaphore (unsignaled -> signaled) and signal the
		// timeline semaphore with this frame's value to advance it.
		VkSemaphoreSubmitInfo signalTimelineInfo{};
		signalTimelineInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
		signalTimelineInfo.semaphore = m_graphicsSemaphore;
		signalTimelineInfo.value = frame.signalValue;
		signalTimelineInfo.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;

		// Wait for rendering to finish before presenting
		VkSemaphoreSubmitInfo signalPresentInfo{};
		signalPresentInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
		signalPresentInfo.semaphore = frame.renderFinished;
		// Signal the render-finished semaphore once color attachment output completes
		signalPresentInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

		std::array<VkSemaphoreSubmitInfo, 2> submitInfos{  signalTimelineInfo, signalPresentInfo };
		VkSubmitInfo2 submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
		submitInfo.waitSemaphoreInfoCount = 1;
		submitInfo.commandBufferInfoCount = 1;
		submitInfo.pCommandBufferInfos = &commandInfo;
		submitInfo.pWaitSemaphoreInfos = &waitInfo;
		submitInfo.signalSemaphoreInfoCount = static_cast<std::uint32_t>(submitInfos.size());
		submitInfo.pSignalSemaphoreInfos = submitInfos.data();

		// If vkQueueSubmit2 does not return VK_SUCCESS, the commands were never
		// submitted to the GPU and none of the signal operations will be executed.
		// DEVICE_LOST / OUT_OF_HOST_MEMORY return Error; anything else is treated
		// as OutOfDate to recreate the swapchain on the next frame.

		const auto submitResult = vkQueueSubmit2(m_graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);

		if(submitResult == VK_ERROR_DEVICE_LOST || submitResult == VK_ERROR_OUT_OF_HOST_MEMORY)
		{
			return RHIResult::Error;
		}
		else if(submitResult != VK_SUCCESS)
		{
			return RHIResult::OutOfDate;
		}
		//Set retire value after submit success
		m_imageAvailableSemaphores[m_frameIndex].retire = m_timeValue;
		const auto presented = swapchain.present(frame.imageIndex,m_graphicsQueue);

		m_frameIndex = (m_frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;

		return presented;
	}
	bool VulkanRHIFrameSync::waitTimeline(std::uint64_t value)const
	{
		std::uint64_t v = value;
		VkSemaphoreWaitInfo waitInfo{};
		waitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
		waitInfo.semaphoreCount = 1;
		waitInfo.pSemaphores = &m_graphicsSemaphore;
		waitInfo.pValues = &v;
		const auto result = vkWaitSemaphores(m_device, &waitInfo, UINT64_MAX);
		return result == VK_SUCCESS;
	}
}
