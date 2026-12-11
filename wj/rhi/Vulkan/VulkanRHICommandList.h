#pragma once
#include"RHICommandList.h"

#include"vulkan/vulkan.h"

#include<memory>
#include<cstdint>

namespace RHI::Vulkan {

	class ResourcesPool;
	class PipelineCache;
	class VulkanRHICommandList final :public RHICommandList
	{
	public: 
		~VulkanRHICommandList()override;
		VulkanRHICommandList(
			VkDevice device, 
			std::uint32_t graphicsQueueFamily, 
			VkCommandBuffer commandBuffer,				
			ResourcesPool& resources, 
			PipelineCache& pipelineCaches);

		//void begin();

		//VkCommandBuffer end();
	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl = nullptr;
	};
}