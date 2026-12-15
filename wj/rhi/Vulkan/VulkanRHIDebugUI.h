#pragma once
#include "RHIDebugUI.h"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace RHI::Vulkan {
	class VulkanRHIDeviceContext;
	class VulkanRHICommandList;

	class VulkanRHIDebugUI final : public RHIDebugUI
	{
	public:
		VulkanRHIDebugUI(VulkanRHIDeviceContext& device,
			const std::vector<std::unique_ptr<VulkanRHICommandList>>& commandLists,
			VkFormat backBufferFormat);
		~VulkanRHIDebugUI() override;

		VulkanRHIDebugUI(const VulkanRHIDebugUI&) = delete;
		VulkanRHIDebugUI& operator=(const VulkanRHIDebugUI&) = delete;
		VulkanRHIDebugUI(VulkanRHIDebugUI&&) = delete;
		VulkanRHIDebugUI& operator=(VulkanRHIDebugUI&&) = delete;

		void initImgui() override;
		void shutDownImgui() override;
		void newFrameImgui() override;
		void renderImgui(std::uint32_t frameIndex) override;

	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl;
	};
}
