# 开发日志

## 
      core/       Logger, Math, Container
      platform/   WindowManager, Input
      rhi/        include/（对外）+ Vulkan/（私有）
      asset/      Loader(glTF/ktx/stb)
      ecs/        World, Entity, SparseSet
      scene/      Scene, Components, Systems, RenderScene extract
      render/     Renderer, FrameGraph, RenderPass, Passes,
                  MeshCache/TextureCache, Cull
      shaders/    Slang 源 + 构建期编译
    main.cpp

## 2026-12-17 ~ ---  
- [ ] 优化，RHICommandList接口（12 - 17，现有接口并没有提供布局转换）
- [ ] 提高VulkanRHIResourcesPool里面的创建资源，删除资源的线程安全性
- [ ] 纹理的多mip上传
- [ ] 增加渲染效果（PBR，ShadowMap)
- [ ] 优化Pass接口
- [ ] 加入线程池
- [ ] 分离场景线程和渲染线程
- [ ] 加载Sponza模型
- [ ] 优化代码


## 2026-12-10 ~ 12-14 工程结构重组

基础 RHI 封装、模型加载、bindless 贴图跑通之后，对目录和构建做了一轮整理

**目录**

```
wRendererj/
├─ CMakeLists.txt          # 只做全局配置、聚合子目录、链接主程序
├─ external/               # 全部第三方库（submodule / 预编译包）
├─ wj/
│  ├─ core/                # Logger
│  ├─ platform/            # 窗口、输入（GLFW 封装）
│  ├─ render/             # 管理渲染逻辑，在main里面初始化window，RHIDevice，并且加载数据
│  ├─ rhi/
│  │  ├─ include/          # 对外接口（PUBLIC 导出）
│  │  └─ Vulkan/           # Vulkan 后端实现（PRIVATE，不导出）
│  ├─ scene/               # Camera、SceneManager
│  └─ shaders/             # Slang 源文件 + 编译规则
├─ Asset/                  # DamagedHelmet、Sponza（Git LFS）
└─ docs/
```
**Render**: renderer构造会初始化刚刚的vertexBuffer，indexBuffer，以及UBO（每一帧会改变的数据），SSBO（不会频繁变化的参数），用一个标志记录是否重建，
main.cpp里面在开始检查窗口尺寸是否变化以及render里面的标志为，如果其一为true就会重建交换链，并且待遇renderer.resize(params)
main.cpp会更新相机参数，最后调用renderer.render（params），内部会检查当前持有的场景数据版本是否与场景本身的版本相同，如果不同说明场景的资源发生变化，会重建vertexBuffer，以及indexBuffer

**着色器编译独立**：shader 编译函数和 target 从根 CMakeLists 挪到 `wj/shaders/CMakeLists.txt`，产物仍输出到 `build/Shaders/`（RHI 的 `SHADER_DIR` 宏依赖该路径）

`find_package(Vulkan)` 放在子目录里创建的是目录作用域导入 target，兄弟目录 `wj/rhi` 链接 `Vulkan::Vulkan` 会报 target not found，必须放顶层
![模型贴图加载](screenshots/basicModelLoad.png)

**RHI 转纯虚接口**

- 应用层只依赖 `RHIDevice` / `RHICommandList` 两个抽象接口，Vulkan 细节全部收进后端
- `beginFrame()` 返回 `RHIFrame`（commandList / backBuffer / frameIndex / extent），`endFrame()` 无参；`nullopt` 表示交换链失效，`false` 表示 present 失败
- 资源创建统一返回句柄：`createBuffer` / `createTexture` / `createSampler` / `createGraphicsPipeline`
- `rhi/include` 公开给依赖方；Vulkan / vk-bootstrap / VMA / SPIRV-Reflect 链接全部 PRIVATE
- 旧后端（RenderContext / CommandList / Device / Swapchain / FrameSync / ResourcesPool / Upload / PipelineCache / DeferredDeleter / Common，共 9 个 cpp）在新 `VulkanRHI*` 并行迁移完成后整体删除，`to*Resource` 转换函数也随之删掉
- 整体接口和流程见 [RHI.md](RHI.md)
![重构后的RHI目录](screenshots/newRHIStructure.png)

## 2026-12-08 ~ 12-10 Bindless 强制描述符布局

- 全局 pipeline layout + bindless descriptor set：`gFrame`（每帧 UBO）、`gTextures[]`、`gSamplers[]`、`gMaterials`，设计见 [Bindless-Layout.md](Bindless-Layout.md)
- 加载 DamagedHelmet、Sponza，走 staging buffer → device local，纹理经 stb 解码写入 bindless 数组
- Camera + UBO 每帧更新，WASD 移动
- 接入 spdlog，编译期日志级别：Debug 全开，Release 只留 WARN 以上
- Git LFS 管理资产

## 2026-11-15 ~ 12-01 RHI 从零到可运行

- 11-16：第一个三角形，graphics pipeline + viewport/scissor
- 11-17：timeline semaphore 同步资源上传与使用
- 11-18：debug utils 资源命名；重划 RHI 层边界（平台无关类型 / 资源句柄）
- 11-19 ~ 11-21：延迟销毁（DeferredDeleter），资源销毁延迟 `FRAMES_IN_FLIGHT` 帧
- 11-22：SPIR-V 反射基础；11-24 ~ 11-26：重构代码框架、引入 SPIRV-Reflect
- 11-28：加载 DamagedHelmet
- 12-01：整理架构思路