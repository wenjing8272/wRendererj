#pragma once

#include<memory>

namespace RHI {
	class RHIDevice;
}

namespace Scene {
	class SceneManager;
	class Camera;
}

namespace Render {
	class Renderer {
	public:
		~Renderer();
		explicit Renderer(const RHI::RHIDevice& device);

		void render(Scene::SceneManager& scene, Scene::Camera& camera);
		bool getSwapchainDirty();
	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl = nullptr;
	};
}