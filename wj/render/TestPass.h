#pragma once
#include"RenderPass.h"
#include"RHITypes.h"

namespace RHI {
	class RHIDevice;
	class RHICommandList;
}

namespace Scene {
	class SceneManager;
}

namespace Render {

	class TestPass final :public RenderPass
	{
	public:
		TestPass(RHI::RHIDevice& device, const Scene::SceneManager& scene,
			RHI::BufferHandle vertexBuffer, RHI::BufferHandle indexBuffer);

		~TestPass() override;
		void resize(std::uint32_t width, std::uint32_t height) override;
		void execute(RHI::RHICommandList& commandList, std::uint32_t frameIndex, const Scene::SceneManager& scene)override;
		void updateGeometry(RHI::BufferHandle vertexBuffer, RHI::BufferHandle indexBuffer)override;

	private:
		RHI::PipelineHandle m_pipeline{};
		RHI::BufferHandle m_vertexBuffer{};
		RHI::BufferHandle m_indexBuffer{};
		std::uint32_t m_width{ 0 };
		std::uint32_t m_height{ 0 };
	};
}
