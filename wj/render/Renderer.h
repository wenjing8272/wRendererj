#pragma once

#include<memory>
#include<cstdint>

namespace RHI {
	class RHIDevice;
}

namespace Scene {
	class SceneManager;
	class Camera;
}

namespace UI {
	class UI;
}

namespace Render {
	class Renderer {
	public:
		~Renderer();
		explicit Renderer(RHI::RHIDevice& device, Scene::SceneManager& scene,
			std::uint32_t width, std::uint32_t height);

		void render(const Scene::SceneManager& scene, const Scene::Camera& camera,const UI::UI& ui);
		void resize(std::uint32_t width, std::uint32_t height);

		bool getSwapchainDirty() const;
	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl = nullptr;
	};
}
