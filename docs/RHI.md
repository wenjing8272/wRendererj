
## RHI：资源通过句柄传递
```
RHI：
	RHITypes：平台无关的枚举，结构体

	RHIResource：平台无关的资源封装

Vulkan：
	RenderContext：初始化接口中心封装，RenderContext负责创建和管理Vulkan的实例、设备、交换链、渲染通道等资源
	
	CommandList：封装了Vulkan的命令缓冲区，提供了简单的接口，减少模块间耦合，CommandList的创建和销毁由RenderContext管理，CommandList的使用由Renderer管理

	Common：里面封装了Vulkan的常用工具函数，意思从Vulkan的类型转换

	DeferredDeleter：延迟销毁资源，DeferredDeleter的创建和销毁由RenderContext管理

	Device：Vulkan的相关初始化，instance，physicalDevice，device，surface等Vulkan的基础初始化

	SwapChain：用于管理交换链重建，每帧获取交换链以及最后提交给呈现队列

	FrameSync：管理帧于帧之间的同步

	PipelineCache：创建Pipeline，反射Common Shader

	Upload：上传资源

```

## RHIDevice.h

	作为公共接口提供，图形API的服务：
	
	创建和销毁Buffer，Texture，Pipeline等这些图形资源，
	返回句柄(将Vulkan实现隐藏在后端，并且方便管理和重用)

	提供中间交换链接口，在Present失败，或者开始获取交换链失败，
	需要重新获取窗口大小重建交换链

	获取交换链格式的接口（交换链的Extent一般和传入的窗口Extent相同，暂时没有提供接口，
	TextureHandle在CommandList会提供这一帧的可绘制的交换链，也没有提供）
	（交换链的Image，以及ImageView统一在ResourcesPool里面管理，在重建交换链的时候
	会注销并重新创建交换链获取注册
	）

## VulkanRHIDevice.h / VulkanRHIDevice.cpp
	具体后端接口实现

## 重构后的目录与接口

	上面提到的 RenderContext / CommandList / Device / SwapChain / Common 等旧类
	已经迁移成 VulkanRHI* 实现，并放进 Vulkan/ 目录，只对 RHI 内部可见。

	rhi/
		include/            对外接口，PUBLIC 导出
			RHITypes.h          平台无关的枚举、Handle、InitResource 等
			RHIResource.h       资源描述结构：BufferResource/TextureResource/SamplerResource/GraphicsPipeline
			RHIDevice.h         RHIDevice 接口、RHIFrame、createRHIDevice
			RHICommandList.h    命令列表接口
			DescriptorLayout.h  描述符布局常量（MAX_FRAMES_IN_FLIGHT 等）

		Vulkan/             后端实现，PRIVATE 不导出
			VulkanRHIDevice         设备门面：资源创建/销毁、beginFrame/endFrame、resize
			VulkanRHIDeviceContext  instance/physicalDevice/device/surface/队列
			VulkanRHISwapchain      交换链创建与重建
			VulkanRHIFrameSync      每帧同步，时间线信号量
			VulkanRHIResourcesPool  资源池：句柄分配、VMA 分配、外部交换链图像注册
			VulkanRHIUpload         上传路径：staging -> device local
			VulkanRHIPipelineCache  管线缓存
			VulkanRHIDeferredDeleter 基于时间线的延迟销毁

	链接规则：Vulkan / vk-bootstrap / VMA / SPIRV-Reflect 全部 PRIVATE，
	依赖方只链接 RHI、只用 include/ 下的接口

## 资源创建与帧流程

	资源描述统一用 RHIResource.h 的结构，创建时传描述、返回句柄，
	句柄只含 index + generation，应用层不接触 VkBuffer / VkImage / VmaAllocation：

		BufferHandle   createBuffer(const BufferResource& bufferRes, const void* initialData = nullptr);
		TextureHandle  createTexture(const TextureResource& textureRes);
		SamplerHandle  createSampler(const SamplerResource& samplerRes);
		PipelineHandle createGraphicsPipeline(const GraphicsPipeline& graphicsPipeline);

	一帧的流程：

		auto frame = device->beginFrame();   // nullopt = 交换链失效
		frame->commandList->beginRendering(frame->backBuffer, renderArea, depthTexture);
		... bind / draw ...
		frame->commandList->endRendering(frame->backBuffer);
		if (!device->endFrame()) swapchainDirty = true;   // present 失败，下一帧重建交换链

	销毁统一走 device->destroy(handle)，实际释放延迟到 GPU 时间线越过该资源最后使用的一帧

