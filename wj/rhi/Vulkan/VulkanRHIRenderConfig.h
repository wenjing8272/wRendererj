#pragma once
#include"RHITypes.h"
#include<cstdint>
#include<vulkan/vulkan.h>

namespace RHI::Vulkan {

	class VulkanRHICommandList;

	// 一帧的数据：同步对象由 VulkanRHIFrameSync 填，渲染目标和录制入口由设备侧填
	struct VulkanRHIFrame
	{
		std::uint32_t frameIndex{ 0 };
		std::uint32_t imageIndex{ 0 };
		std::uint64_t signalValue{ 0 };
		VkSemaphore imageAvailable{ VK_NULL_HANDLE };
		VkSemaphore renderFinished{ VK_NULL_HANDLE };
		VkCommandBuffer commandBuffer{ VK_NULL_HANDLE };

		VkImage image{ VK_NULL_HANDLE };
		VkImageView imageView{ VK_NULL_HANDLE };
		Area2D area{};
		VulkanRHICommandList* commandList{ nullptr };
	};
	struct VulkanRHITransitionInformation
	{
		VkImageLayout oldLayout{ VK_IMAGE_LAYOUT_UNDEFINED };
		VkImageLayout newLayout{ VK_IMAGE_LAYOUT_UNDEFINED };
		VkAccessFlags srcAccessMask{};
		VkAccessFlags dstAccessMask{};
		VkPipelineStageFlags srcPipelineMask{};
		VkPipelineStageFlags dstPipelineMask{};
		VkImageAspectFlags accessFlags{ VK_IMAGE_ASPECT_COLOR_BIT };
	};
}
