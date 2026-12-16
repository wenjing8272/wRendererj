#pragma once

#include <cstdint>

namespace RHI {
	class RHIDebugUI {
	public:
		RHIDebugUI() = default;

		virtual ~RHIDebugUI() = default;

		// Initialize ImGui
		virtual void initImgui() = 0;

		// Shut down ImGui
		virtual void shutDownImgui() = 0;

		// Per-frame data
		virtual void newFrameImgui() = 0;

		// Render the ImGui draw data
		virtual void renderImgui(std::uint32_t frameIndex) = 0;
	};
}