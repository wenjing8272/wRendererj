#include "VulkanRHIDebugUI.h"
#include "VulkanRHIDeviceContext.h"
#include "VulkanRHICommandList.h"

#include "DescriptorLayout.h"

#include "imgui.h"
#include "imgui_impl_vulkan.h"

#include <Logger.h>

#include <string>

namespace RHI::Vulkan {
	struct VulkanRHIDebugUI::Impl
	{
		Impl(VulkanRHIDeviceContext& device,
			const std::vector<std::unique_ptr<VulkanRHICommandList>>& commandLists,
			VkFormat backBufferFormat)
			: device(&device)
			, commandLists(&commandLists)
			, backBufferFormat(backBufferFormat)
		{
		}

		VulkanRHIDeviceContext* device = nullptr;
		const std::vector<std::unique_ptr<VulkanRHICommandList>>* commandLists = nullptr;
		VkFormat backBufferFormat = VK_FORMAT_UNDEFINED;

		bool isInit = false;
	};

	namespace {
		void checkVkResult(VkResult result)
		{
			if (result == VK_SUCCESS) return;
			WJ_LOG_FATAL("Dear ImGui Vulkan backend failed, VkResult: {}",
				std::to_string(static_cast<int>(result)));
		}
	}

	VulkanRHIDebugUI::VulkanRHIDebugUI(VulkanRHIDeviceContext& device,
		const std::vector<std::unique_ptr<VulkanRHICommandList>>& commandLists,
		VkFormat backBufferFormat)
		: m_impl(std::make_unique<Impl>(device, commandLists, backBufferFormat))
	{
	}

	VulkanRHIDebugUI::~VulkanRHIDebugUI() = default;

	void VulkanRHIDebugUI::initImgui()
	{
		if (m_impl->isInit)return;
		ImGui_ImplVulkan_InitInfo info{};
		info.ApiVersion = VK_API_VERSION_1_3;
		info.Instance = m_impl->device->instance();
		info.PhysicalDevice = m_impl->device->physicalDevice();
		info.Device = m_impl->device->get();
		info.QueueFamily = m_impl->device->graphics().family;
		info.Queue = m_impl->device->graphics().handle;
		info.DescriptorPoolSize = 64;   // Backend creates and owns its descriptor pool.
		info.MinImageCount = MAX_FRAMES_IN_FLIGHT;
		info.ImageCount = MAX_FRAMES_IN_FLIGHT;
		info.UseDynamicRendering = true;
		info.MinAllocationSize = 1024 * 1024;
		info.CheckVkResultFn = checkVkResult;

		// ImGui draws inside the scene's dynamic rendering pass, which has a D32_SFLOAT depth attachment.
		info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &m_impl->backBufferFormat;
		info.PipelineInfoMain.PipelineRenderingCreateInfo.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;

		if (!ImGui_ImplVulkan_Init(&info))
			WJ_LOG_FATAL("ImGui_ImplVulkan_Init failed");

		ImGui_ImplVulkan_SetMinImageCount(MAX_FRAMES_IN_FLIGHT);

		m_impl->isInit = true;
	}

	void VulkanRHIDebugUI::shutDownImgui()
	{
		if (!m_impl->isInit)return;
		vkQueueWaitIdle(m_impl->device->graphics().handle);
		ImGui_ImplVulkan_Shutdown();

		m_impl->isInit = false;
	}

	void VulkanRHIDebugUI::newFrameImgui()
	{
		if (!m_impl->isInit)return;
		ImGui_ImplVulkan_NewFrame();
	}

	void VulkanRHIDebugUI::renderImgui(std::uint32_t frameIndex)
	{
		if (!m_impl->isInit)return;
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(),
			m_impl->commandLists->at(frameIndex)->getCommandBuffer());
	}
}
