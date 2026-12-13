#pragma once

#include<cstdint>
#include"RHITypes.h"

namespace RHI{
	class RHICommandList;
}

namespace Scene {
	class SceneManager;
}

namespace Render {
	class RenderPass {
	public:
		virtual ~RenderPass() = default;
		virtual void resize(std::uint32_t width, std::uint32_t height) = 0;
		virtual void execute(RHI::RHICommandList& commandList, std::uint32_t frameIndex, const Scene::SceneManager& scene) = 0;
		virtual void updateGeometry(RHI::BufferHandle vertexBuffer, RHI::BufferHandle indexBuffer) = 0;
	};
}