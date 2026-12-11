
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

