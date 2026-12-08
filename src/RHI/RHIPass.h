#pragma once
#include"RHIResource.h"

namespace RHI {

	struct RHIPass
	{
		PipelineHandle handle{};

		PipelineType pipelineType{};

		TextureResource textureRes{};


	};
}
