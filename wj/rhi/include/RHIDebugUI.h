#pragma once

#include <cstdint>

namespace RHI {
	class RHIDebugUI {
	public:
		RHIDebugUI() = default;

		virtual ~RHIDebugUI() = default;

		virtual void initImgui() = 0;
		virtual void shutDownImgui() = 0;
		virtual void newFrameImgui() = 0;
		virtual void renderImgui(std::uint32_t frameIndex) = 0;
	};
}