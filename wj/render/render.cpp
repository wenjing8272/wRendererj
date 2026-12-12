#include"render.h"
#include"Logger.h"
#include"RHIDevice.h"
#include"SceneManager.h"
#include"Camera.h"

namespace Render {
	struct Renderer::Impl {

		explicit Impl() = default;
		~Impl();

		const RHI::RHIDevice* device = nullptr;

		bool swapchainDirty = false;
	};
	Renderer::Impl::~Impl()
	{

	}

	Renderer::Renderer(const RHI::RHIDevice& device):m_impl(std::make_unique<Impl>())
	{
		WJ_LOG_INFO("create renderer");
		m_impl->device = &device;
	}
	Renderer::~Renderer()
	{
		WJ_LOG_INFO("destroy renderer");
	}

	bool Renderer::getSwapchainDirty()
	{
		return m_impl->swapchainDirty;
	}

	void Renderer::render(Scene::SceneManager& scene, Scene::Camera& camera)
	{

	}
}