#pragma once
#include"VulkanRHIRenderConfig.h"
#include<vulkan/vulkan.h>
#include<DescriptorLayout.h>

#include<vector>
#include<array>
#include<optional>

namespace RHI::Vulkan {
	class VulkanRHISwapchain;

	class VulkanRHIFrameSync {
	public:
		VulkanRHIFrameSync(VkDevice device,VkQueue graphicsQueue);
		~VulkanRHIFrameSync();
		VulkanRHIFrameSync(const VulkanRHIFrameSync& otherFrameSync) = delete;
		VulkanRHIFrameSync& operator=(const VulkanRHIFrameSync& otherFrameSync) = delete;
		VulkanRHIFrameSync(VulkanRHIFrameSync&& otherFrameSync) = delete;
		VulkanRHIFrameSync& operator=(VulkanRHIFrameSync&& otherFrameSync) = delete;
		std::optional<VulkanRHIFrame> frameBegin(VulkanRHISwapchain& swapchain);
		RHIResult frameEnd(const VulkanRHIFrame& frame, VulkanRHISwapchain& swapchain);

		// Largest timeline value submitted to the graphics queue: all previously submitted work is <= this value
		std::uint64_t currentTimelineValue() const { return m_timeValue; }
		VkSemaphore timelineSemaphore() const { return m_graphicsSemaphore; }
	private:
		bool waitTimeline(std::uint64_t value)const;
		void destroy();
		struct Slot
		{
			std::uint32_t retire{ 0 };
			VkSemaphore acquired{ VK_NULL_HANDLE };
		};
		std::array<Slot,MAX_FRAMES_IN_FLIGHT> m_imageAvailableSemaphores;
		VkSemaphore m_graphicsSemaphore = VK_NULL_HANDLE;
		VkDevice m_device = VK_NULL_HANDLE;
		VkQueue m_graphicsQueue = VK_NULL_HANDLE;
		std::uint64_t m_timeValue{ 0 };
		std::uint32_t m_frameIndex{ 0 };
	};
}
