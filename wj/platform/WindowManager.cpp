#include"WindowManager.h"

#include<Logger.h>

#include<stdexcept>
#define GLFW_EXPOSE_NATIVE_WIN32
#include<GLFW/glfw3native.h>

#include"Input.h"

namespace Platform {
	WindowManager::WindowManager(std::uint32_t width, std::uint32_t height) : m_width(width), m_height(height)
	{

	}
	WindowManager::~WindowManager()
	{
		m_input.reset();
		if (m_window)glfwDestroyWindow(m_window);
		glfwTerminate();
	}
	void WindowManager::createWindow()
	{
		if (!glfwInit())
		{
			WJ_LOG_FATAL("Failed to initialize GLFW");
		}
		m_isWindowCreated = true;
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
		m_window = glfwCreateWindow(m_width, m_height, "wRendererj", nullptr, nullptr);
		if (m_window == nullptr)
		{
			WJ_LOG_FATAL("Failed to create GLFW window");
		}
		// Input callbacks are handled by Input
		m_input = std::make_unique<Input>(m_window);
	}
	const RHI::NativeResources WindowManager::getNativeResources() const
	{
		if (!m_isWindowCreated)
		{
			WJ_LOG_FATAL("Window has not been created yet");
		}
		RHI::NativeResources native;
		native.display = GetModuleHandle(nullptr);
		native.window = glfwGetWin32Window(m_window);
		return native;
	}
	const std::vector<std::string> WindowManager::getRequiredInstanceExtensions() const
	{
		if (!m_isWindowCreated)
		{
			WJ_LOG_FATAL("Window has not been created yet");
		}
		uint32_t glfwExtensionCount = 0;
		const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
		if (glfwExtensions == nullptr)
		{
			WJ_LOG_FATAL("Failed to get required instance extensions from GLFW");
		}
		std::vector<std::string> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
		return extensions;
	}
	Input& WindowManager::input()
	{
		if (!m_input)
		{
			WJ_LOG_FATAL("Window has not been created yet");
		}
		return *m_input;
	}
	const Input& WindowManager::input() const
	{
		if (!m_input)
		{
			WJ_LOG_FATAL("Window has not been created yet");
		}
		return *m_input;
	}
	const bool WindowManager::windowShouldClose() const
	{
		return glfwWindowShouldClose(m_window);
	}
	void WindowManager::pollEvents() const
	{
		glfwPollEvents();
	}
	const RHI::Extent2D WindowManager::getFramebufferSize() const
	{
		int width, height;
		glfwGetFramebufferSize(m_window, &width, &height);
		return { static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height) };
	}
	void WindowManager::waitEvents() const
	{
		glfwWaitEvents();
	}
}
