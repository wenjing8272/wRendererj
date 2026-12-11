#include"VulkanRHICommandList.h"

#include"Logger.h"

#include"ResourcesPool.h"
#include"PipelineCache.h"

namespace RHI::Vulkan {
	struct VulkanRHICommandList::Impl {
		VkDevice device{ VK_NULL_HANDLE };
		std::uint32_t graphicsQueueFamily{ 0 };

		VkCommandBuffer commandBuffer{ VK_NULL_HANDLE };
		ResourcesPool* resources{ nullptr };
		PipelineCache* pipelineCache{ nullptr };
	};

	VulkanRHICommandList::~VulkanRHICommandList()
	{
		WJ_LOG_INFO("destroy vulkan rhi command list");
	}

	VulkanRHICommandList::VulkanRHICommandList(
		VkDevice device,
		std::uint32_t graphicsQueueFamily,
		VkCommandBuffer commandBuffer,
		ResourcesPool& resources,
		PipelineCache& pipelineCaches
	):m_impl(std::make_unique<Impl>())
	{
		m_impl->commandBuffer = commandBuffer;
		m_impl->resources = &resources;
		m_impl->device = device;
		m_impl->graphicsQueueFamily = graphicsQueueFamily;
		m_impl->pipelineCache = &pipelineCaches;

		WJ_LOG_INFO("create command list");
	}
}