#pragma once
#include <GLFW/glfw3.h>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "RHITypes.h"

namespace Platform {
	class Input;

	class WindowManager
	{
	public:
		WindowManager(std::uint32_t width, std::uint32_t height);
		~WindowManager();
		WindowManager(const WindowManager& otherWindowManager) = delete;
		WindowManager& operator=(const WindowManager& otherWindowManager) = delete;
		WindowManager(WindowManager&& otherWindowManager) = delete;
		WindowManager& operator=(WindowManager&& otherWindowManager) = delete;

		// Creates the window; the native handles and extension list passed to Vulkan are only available after creation
		void createWindow();
		const RHI::NativeResources getNativeResources() const;
		const std::vector<std::string> getRequiredInstanceExtensions() const;

		Input& input();
		const Input& input() const;

		const bool windowShouldClose() const;
		void pollEvents() const;

		const RHI::Extent2D getFramebufferSize() const;
		void waitEvents() const;

		GLFWwindow* getGLFWWindow()const { return m_window; }
	private:
		std::uint32_t m_width{ 0 };
		std::uint32_t m_height{ 0 };
		bool m_isWindowCreated{ false };
		GLFWwindow* m_window{ nullptr };
		std::unique_ptr<Input> m_input;
	};
}
