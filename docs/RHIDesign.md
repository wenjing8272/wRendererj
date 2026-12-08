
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