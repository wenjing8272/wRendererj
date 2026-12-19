#include"TestPass.h"
#include"RHITypes.h"
#include"RHIDevice.h"
#include"RHICommandList.h"
#include"SceneManager.h"

#include"Logger.h"

#include<vector>

namespace Render {
	TestPass::TestPass(RHI::RHIDevice& device, const Scene::SceneManager& scene,
		RHI::BufferHandle vertexBuffer, RHI::BufferHandle indexBuffer)
		: m_vertexBuffer(vertexBuffer)
		, m_indexBuffer(indexBuffer)
	{
		WJ_LOG_INFO("create test pass");

		std::vector<RHI::DynamicState> dynamics = { RHI::DynamicState::Viewport,RHI::DynamicState::Scissor };

		RHI::GraphicsPipeline test{
			.vertexName = "mainVert",
			.fragmentName = "mainFrag",
			.shaderFile = "test.spv",
			.vertexBinding = scene.getVertexBinding(),
			.vertexAttribute = scene.getVertexAttribute(),
			.primitiveTopology = RHI::PrimitiveTopology::TriangleList,
			.rasterizer = {.polygonMode = RHI::PolygonMode::Fill,.cullMode = RHI::CullMode::None,.frontFace = RHI::FrontFace::Clockwise},
			.depthBiasEnable = false,
			.sampleCount = RHI::SampleCount::e1,
			.dynamicStates = dynamics,
			.debugName = "testPipeline"
		};
		m_pipeline = device.createGraphicsPipeline(test);
	}
	TestPass::~TestPass()
	{
		WJ_LOG_INFO("destroy test pass");
	}
	void TestPass::resize(std::uint32_t width, std::uint32_t height)
	{
		m_width = width;
		m_height = height;
	}
	void TestPass::updateGeometry(RHI::BufferHandle vertexBuffer, RHI::BufferHandle indexBuffer)
	{
		m_vertexBuffer = vertexBuffer;
		m_indexBuffer = indexBuffer;
	}
	void TestPass::execute(RHI::RHICommandList& commandList, std::uint32_t frameIndex, const Scene::SceneManager& scene)
	{
		const RHI::Area2D renderArea{ {0,0}, {m_width,m_height} };
		commandList.bindPipeline(m_pipeline);
		commandList.bindDescriptorSet(frameIndex);
		commandList.setViewport({ .x = 0.0f,.y = 0.0f,.width = static_cast<float>(m_width),.height = static_cast<float>(m_height),.minDepth = 0.0f,.maxDepth = 1.0f });
		commandList.setScissor(renderArea);
		commandList.bindVertexBuffer(m_vertexBuffer);
		commandList.bindIndexBuffer(m_indexBuffer);
		const auto& meshes = scene.getMesh();
		for (const auto& node : scene.getNodes())
		{
			PushConstant pc{};
			pc.modelMatrix = node.modelMatrix;
			for (const auto& sub : meshes[node.meshIndex].submeshes)
			{
				pc.materialIndex = sub.materialIndex;
				commandList.pushConstants(&pc, RHI::ShaderStageFlags::Vertex | RHI::ShaderStageFlags::Fragment, 0, sizeof(PushConstant));
				commandList.drawIndex(sub.indexCount, 1, sub.firstIndex, 0, 0);
			}
		}
	}
}
