#pragma once
#include"RHITypes.h"
#include<cstdint>
#include<vulkan/vulkan.h>

namespace RHI::Vulkan {

	class VulkanRHICommandList;

	// Per-frame data: sync objects are filled by VulkanRHIFrameSync, render target and recording entry by the device side
	struct VulkanRHIFrame
	{
		std::uint32_t frameIndex{ 0 };
		std::uint32_t imageIndex{ 0 };
		std::uint64_t signalValue{ 0 };
		VkSemaphore imageAvailable{ VK_NULL_HANDLE };
		VkSemaphore renderFinished{ VK_NULL_HANDLE };
		VkCommandBuffer commandBuffer{ VK_NULL_HANDLE };

		Area2D area{};
		VulkanRHICommandList* commandList{ nullptr };

		RHIResult acquireResult{ RHIResult::Success };
	};
}
