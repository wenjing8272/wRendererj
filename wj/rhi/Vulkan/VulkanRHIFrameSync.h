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
		bool frameEnd(const VulkanRHIFrame& frame, VulkanRHISwapchain& swapchain);

		// 已提交到图形队列的最大 timeline 值：此刻之前提交的 work 都 ≤ 这个值
		std::uint64_t currentTimelineValue() const { return m_timeValue; }
		VkSemaphore timelineSemaphore() const { return m_graphicsSemaphore; }
	private:
		const bool waitTimeline(std::uint64_t value)const;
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
