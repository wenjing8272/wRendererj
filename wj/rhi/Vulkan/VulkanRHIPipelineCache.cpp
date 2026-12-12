#include"VulkanRHIPipelineCache.h"
#include"VulkanRHICommon.hpp"
#include"VulkanRHIDeferredDeleter.h"

#include<Logger.h>

#include<cassert>
#include<fstream>

namespace RHI::Vulkan {

	VulkanRHIPipelineCache::VulkanRHIPipelineCache(VkDevice device, const std::vector<VkDescriptorSetLayout>& setLayouts,
		const VkPushConstantRange& pushRange, VulkanRHIDeferredDeleter& deferredDeleter):
		m_device(device), m_deferredDeleter(&deferredDeleter)
	{
		createPipelineLayout(setLayouts,pushRange);
	}
	void VulkanRHIPipelineCache::createPipelineLayout(const std::vector<VkDescriptorSetLayout>& setLayouts, const VkPushConstantRange& pushRange)
	{

		VkPipelineLayoutCreateInfo pipelineLayoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
		pipelineLayoutInfo.pushConstantRangeCount = 1;
		pipelineLayoutInfo.pPushConstantRanges = &pushRange;
		pipelineLayoutInfo.setLayoutCount = static_cast<std::uint32_t>(setLayouts.size());
		pipelineLayoutInfo.pSetLayouts = setLayouts.data();

		if (vkCreatePipelineLayout(m_device, &pipelineLayoutInfo, nullptr, &m_pipelineLayout) != VK_SUCCESS)
		{
			WJ_LOG_FATAL("Failed to create pipeline layout");
		}
		DebugName::set(m_pipelineLayout, "pipeline layout");
	}
	VulkanRHIPipelineCache::~VulkanRHIPipelineCache()
	{
		WJ_LOG_DEBUG("destroy pipeline cache");
		for (auto& pipeline : m_pipelines)
		{
			if (pipeline.pipeline != VK_NULL_HANDLE)
			{
				pipeline.alive = false;
				vkDestroyPipeline(m_device, pipeline.pipeline, nullptr);
			}
		}
		if (m_pipelineLayout != VK_NULL_HANDLE)
		{
			vkDestroyPipelineLayout(m_device, m_pipelineLayout, nullptr);
		}
	}
	const std::vector<std::uint32_t> VulkanRHIPipelineCache::readShader(const std::filesystem::path& shaderFile)
	{
		std::ifstream file(shaderFile, std::ios::ate | std::ios::binary);
		if (!file.is_open())
		{
			WJ_LOG_FATAL("Failed to open shader file");
		}

		const std::streampos end = file.tellg();
		const auto size = static_cast<std::size_t>(end);
		assert(size % 4 == 0 && "shader file destroy");
		std::vector<std::uint32_t>code(size / 4);

		file.seekg(0, std::ios::beg);
		if (!file.read(reinterpret_cast<char*>(code.data()), static_cast<std::streamsize>(size)))
		{
			WJ_LOG_FATAL("Failed to read shader file");
		}

		return code;
	}
	PipelineHandle VulkanRHIPipelineCache::createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline)
	{
		//std::cout << "current directory: " << std::filesystem::current_path() << '\n';

		//read shader code


		std::filesystem::path shaderPath = SHADER_DIR / graphicsPipeline.shaderFile;
		WJ_LOG_DEBUG("shader dir: {}", shaderPath.string());
		auto shaderData = readShader(shaderPath);

		VkShaderModuleCreateInfo shaderCreateInfo = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
		shaderCreateInfo.codeSize = shaderData.size() * sizeof(std::uint32_t);
		shaderCreateInfo.pCode = shaderData.data();

		VkShaderModule shaderModule;
		if (vkCreateShaderModule(m_device, &shaderCreateInfo, nullptr, &shaderModule) != VK_SUCCESS)
		{
			WJ_LOG_FATAL("Failed to create shader module");
		}

		VkPipelineShaderStageCreateInfo vertexShaderInfo{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
		vertexShaderInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
		vertexShaderInfo.module = shaderModule;
		vertexShaderInfo.pName = graphicsPipeline.vertexName;

		VkPipelineShaderStageCreateInfo fragmentShaderInfo{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
		fragmentShaderInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragmentShaderInfo.module = shaderModule;
		fragmentShaderInfo.pName = graphicsPipeline.fragmentName;

		std::vector<VkPipelineShaderStageCreateInfo> shaderStages{vertexShaderInfo, fragmentShaderInfo};

		////read shader reflect info
		//std::filesystem::path shaderReflectPath = graphicsPipeline.shaderFile;
		//shaderReflectPath += ".reflect.json";
		//std::ifstream file(shaderReflectPath);
		////std::cout << "shader path: " << shaderPath << '\n';
		//assert(file.is_open());

		//json root = json::parse(file);
		//const json& entryPoints = root.at("entryPoints");

		//if (entryPoints.empty())std::cout << "shader reflect json is empty" << '\n';

		std::uint32_t index = acquireIndex(m_pipelines);
		auto& pipeline = m_pipelines[index];

		//for (const json& i : entryPoints)
		//{
		//	VkPipelineShaderStageCreateInfo info{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
		//	std::string name = i.at("name").get<std::string>();
		//	std::cout << "name: " << name << '\n';
		//	std::string stage = i.at("stage").get<std::string>();

		//	pipeline.shaderName.emplace_back(stage,name);

		//	info.module = shaderModule;
		//	info.pName = pipeline.shaderName.back().second.c_str();

		//	if (stage == "vertex")
		//	{
		//		info.stage = VK_SHADER_STAGE_VERTEX_BIT;
		//	}
		//	else if (stage == "fragment")
		//	{
		//		info.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		//	}
		//	else
		//	{
		//		throw std::runtime_error("shader stage no support");
		//	}
		//	shaderStages.push_back(info);
		//}

		std::vector<VkVertexInputAttributeDescription> attributeDescriptions;
		for (const auto& i : graphicsPipeline.vertexAttribute)
		{
			if (!i.isValid())
			{
				WJ_LOG_FATAL("vertex attribute no valid");
			}
			auto& attributeDescription = attributeDescriptions.emplace_back();
			attributeDescription.location = i.location;
			attributeDescription.binding = i.binding;
			attributeDescription.format = userToVK(i.format);
			attributeDescription.offset = i.offset;
		}

		std::vector<VkVertexInputBindingDescription> bindingDescriptions;
		for (const auto& i : graphicsPipeline.vertexBinding)
		{
			if (!i.isValid())
			{
				WJ_LOG_FATAL("vertex binding no valid");
			}
			auto& bindingDescription = bindingDescriptions.emplace_back();
			bindingDescription.binding = i.binding;
			bindingDescription.stride = i.stride;
			if (i.isPerInstance)
			{
				bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;
			}
			else
			{
				bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
			}
		}

		VkPipelineVertexInputStateCreateInfo vertexInputState{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
		vertexInputState.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size());
		vertexInputState.pVertexAttributeDescriptions = attributeDescriptions.data();
		vertexInputState.vertexBindingDescriptionCount = static_cast<uint32_t>(bindingDescriptions.size());
		vertexInputState.pVertexBindingDescriptions = bindingDescriptions.data();

		VkPipelineInputAssemblyStateCreateInfo assemblyState{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
		assemblyState.topology = userToVK(graphicsPipeline.primitiveTopology);

		VkPipelineViewportStateCreateInfo viewportState{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
		viewportState.scissorCount = 1;
		viewportState.viewportCount = 1;

		std::vector<VkDynamicState> dynamicStates;
		dynamicStates.reserve(graphicsPipeline.dynamicStates.size());
		bool hasViewport = false;
		bool hasScissor = false;
		for (const auto state : graphicsPipeline.dynamicStates)
		{
			dynamicStates.push_back(userToVK(state));
			hasViewport |= state == DynamicState::Viewport;
			hasScissor |= state == DynamicState::Scissor;
		}
		// viewportState 不提供静态 viewport/scissor，缺对应动态状态时管线创建非法。
		if (!hasViewport || !hasScissor)
		{
			WJ_LOG_FATAL("graphics pipeline requires dynamic viewport and scissor");
		}
		VkPipelineDynamicStateCreateInfo dynamicState{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
		dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
		dynamicState.pDynamicStates = dynamicStates.data();

		VkPipelineRasterizationStateCreateInfo rasterizationState{};
		rasterizationState.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizationState.depthClampEnable = VK_FALSE;
		rasterizationState.rasterizerDiscardEnable = VK_FALSE;
		rasterizationState.cullMode = userToVK(graphicsPipeline.rasterizer.cullMode);
		rasterizationState.frontFace = userToVK(graphicsPipeline.rasterizer.frontFace);
		rasterizationState.depthBiasEnable = userBoolToVK(graphicsPipeline.depthBiasEnable);
		rasterizationState.lineWidth = 1.0f;

		VkPipelineMultisampleStateCreateInfo multisampleState{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
		multisampleState.rasterizationSamples = userToVK(graphicsPipeline.sampleCount);

		VkPipelineColorBlendAttachmentState attachmentState{};
		attachmentState.blendEnable = userBoolToVK(graphicsPipeline.colorAttachment.blendEnable);
		attachmentState.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
			VK_COLOR_COMPONENT_G_BIT |
			VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT;
		VkPipelineColorBlendStateCreateInfo blendState{};
		blendState.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		blendState.logicOpEnable = VK_FALSE;
		blendState.logicOp = VK_LOGIC_OP_COPY;
		blendState.attachmentCount = 1;
		blendState.pAttachments = &attachmentState;

		VkFormat depthFormat = userToVK(graphicsPipeline.depthAttachment.format);
		VkPipelineDepthStencilStateCreateInfo depthStencilState{ VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
		depthStencilState.depthTestEnable = VK_TRUE;
		depthStencilState.depthWriteEnable = VK_TRUE;
		depthStencilState.depthCompareOp = VK_COMPARE_OP_LESS;
		depthStencilState.stencilTestEnable = VK_FALSE;
		depthStencilState.depthBoundsTestEnable = VK_FALSE;

		VkFormat colorFormat = userToVK(graphicsPipeline.colorAttachment.format);
		VkPipelineRenderingCreateInfo renderingInfo{};
		renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		renderingInfo.colorAttachmentCount = 1;
		renderingInfo.pColorAttachmentFormats = &colorFormat;
		renderingInfo.depthAttachmentFormat = depthFormat;

		VkGraphicsPipelineCreateInfo pipelineCreateInfo{};
		pipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipelineCreateInfo.pColorBlendState = &blendState;
		pipelineCreateInfo.pDepthStencilState = &depthStencilState;
		pipelineCreateInfo.pDynamicState = &dynamicState;
		pipelineCreateInfo.pInputAssemblyState = &assemblyState;
		pipelineCreateInfo.pMultisampleState = &multisampleState;
		pipelineCreateInfo.pRasterizationState = &rasterizationState;
		pipelineCreateInfo.pVertexInputState = &vertexInputState;
		pipelineCreateInfo.pViewportState = &viewportState;
		WJ_LOG_DEBUG("shader count: {}", shaderStages.size());
		pipelineCreateInfo.stageCount = static_cast<std::uint32_t>(shaderStages.size());
		pipelineCreateInfo.pStages = shaderStages.data();
		pipelineCreateInfo.layout = m_pipelineLayout;
		pipelineCreateInfo.renderPass = nullptr;
		pipelineCreateInfo.pNext = &renderingInfo;

		if (vkCreateGraphicsPipelines(m_device, {}, 1, &pipelineCreateInfo, nullptr, &pipeline.pipeline) != VK_SUCCESS)
		{
			WJ_LOG_FATAL("Failed to create graphics pipeline");
		}
		DebugName::set(pipeline.pipeline, graphicsPipeline.debugName);

		vkDestroyShaderModule(m_device, shaderModule, nullptr);
		return {index,pipeline.generation};
	}
	void VulkanRHIPipelineCache::destroyPipeline(PipelineHandle pipelineHandle, std::uint64_t retireValue)
	{
		if (!pipelineIsValid(pipelineHandle))return;
		auto& pipeline = m_pipelines[pipelineHandle.index];
		const VkPipeline vkPipeline = pipeline.pipeline;
		pipeline.alive = false;
		pipeline.pipeline = VK_NULL_HANDLE;

		m_deferredDeleter->push(retireValue, [device = m_device, vkPipeline]() {
			vkDestroyPipeline(device, vkPipeline, nullptr);
		});
	}

	VkPipeline VulkanRHIPipelineCache::getPipeline(PipelineHandle pipelineHandle)
	{
		return m_pipelines[pipelineHandle.index].pipeline;
	}
	bool VulkanRHIPipelineCache::pipelineIsValid(PipelineHandle pipelineHandle)
	{
		if (pipelineHandle.index >= m_pipelines.size())return false;
		return m_pipelines[pipelineHandle.index].alive && m_pipelines[pipelineHandle.index].generation == pipelineHandle.generation;
	}
}
