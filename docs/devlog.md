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
- [x] 优化，RHICommandList接口（12 - 17，现有接口并没有提供布局转换）
- [ ] 提高VulkanRHIResourcesPool里面的创建资源，删除资源的线程安全性
- [ ] 纹理的多mip上传
- [ ] 增加渲染效果（PBR，ShadowMap)
- [ ] 优化Pass接口
```
namespace RHI {

// ---------- 描述结构体 ----------
enum class LoadOp  : uint8_t { Load, Clear, DontCare };
enum class StoreOp : uint8_t { Store, DontCare };
enum class IndexType : uint8_t { UInt16, UInt32 };

struct ColorAttachment {
    TextureHandle texture;
    LoadOp  loadOp  = LoadOp::Clear;
    StoreOp storeOp = StoreOp::Store;
    ClearColor clearValue{};
    uint32_t mipLevel = 0;
    uint32_t arrayLayer = 0;
};

struct DepthAttachment {
    TextureHandle texture;               // 无效句柄表示不使用深度
    LoadOp  loadOp  = LoadOp::Clear;
    StoreOp storeOp = StoreOp::Store;
    float    clearDepth   = 1.0f;
    uint32_t clearStencil = 0;
};

struct RenderingInfo {
    static constexpr uint32_t MaxColorAttachments = 8;
    ColorAttachment colors[MaxColorAttachments];
    uint32_t        colorCount = 0;
    DepthAttachment depth;
    Area2D          renderArea;
};

// 与图形 API 无关的资源状态
enum class ResourceState : uint32_t {
    Undefined, RenderTarget, DepthWrite, DepthRead,
    ShaderRead, UnorderedAccess, CopySrc, CopyDst,
    IndirectArgs, Present
};

struct SubresourceRange {
    uint32_t baseMip = 0, mipCount = ~0u;
    uint32_t baseLayer = 0, layerCount = ~0u;
};

struct TextureBarrier {
    TextureHandle    texture;
    ResourceState    before;
    ResourceState    after;
    SubresourceRange range{};
};

struct BufferBarrier {
    BufferHandle  buffer;
    ResourceState before;
    ResourceState after;
};

// ---------- Compute 命令列表 ----------
class ComputeCommandList {
public:
    virtual ~ComputeCommandList() = default;

    virtual void begin() = 0;
    virtual void end() = 0;

    virtual void bindComputePipeline(PipelineHandle pipeline) = 0;
    virtual void bindDescriptorSet(uint32_t setIndex, DescriptorSetHandle set) = 0;
    virtual void pushConstants(const void* data, uint32_t offset, uint32_t size,
                               ShaderStageFlags stages) = 0;     // 用 Flags，可以同时指定多个阶段

    virtual void dispatch(uint32_t x, uint32_t y, uint32_t z) = 0;
    virtual void dispatchIndirect(BufferHandle args, uint64_t offset) = 0;

    // 批量屏障
    virtual void barrier(const TextureBarrier* textures, uint32_t textureCount,
                         const BufferBarrier*  buffers,  uint32_t bufferCount) = 0;

    virtual void copyBuffer(BufferHandle src, uint64_t srcOffset,
                            BufferHandle dst, uint64_t dstOffset, uint64_t size) = 0;
    virtual void copyBufferToTexture(BufferHandle src, uint64_t srcOffset,
                                     TextureHandle dst, uint32_t mip, uint32_t layer) = 0;

    // 调试和性能分析
    virtual void beginEvent(const char* name) = 0;
    virtual void endEvent() = 0;
    virtual void writeTimestamp(QueryPoolHandle pool, uint32_t index) = 0;
};

// ---------- 图形命令列表 ----------
class GraphicsCommandList : public ComputeCommandList {
public:
    virtual void beginRendering(const RenderingInfo& info) = 0;
    virtual void endRendering() = 0;

    virtual void bindGraphicsPipeline(PipelineHandle pipeline) = 0;
    virtual void setViewport(const Viewport& viewport) = 0;
    virtual void setScissor(const Area2D& area) = 0;

    virtual void bindVertexBuffers(uint32_t firstBinding, uint32_t count,
                                   const BufferHandle* buffers, const uint64_t* offsets) = 0;
    virtual void bindIndexBuffer(BufferHandle buffer, uint64_t offset, IndexType type) = 0;

    virtual void draw(uint32_t vertexCount, uint32_t instanceCount,
                      uint32_t firstVertex, uint32_t firstInstance) = 0;
    virtual void drawIndexed(uint32_t indexCount, uint32_t instanceCount,
                             uint32_t firstIndex, int32_t vertexOffset,   // 注意是 int32_t
                             uint32_t firstInstance) = 0;
    virtual void drawIndexedIndirect(BufferHandle args, uint64_t offset,
                                     uint32_t drawCount, uint32_t stride) = 0;
};

// RAII 调试标记，在 RenderDoc 里按 Pass 分组
struct ScopedEvent {
    ComputeCommandList& cmd;
    ScopedEvent(ComputeCommandList& c, const char* name) : cmd(c) { cmd.beginEvent(name); }
    ~ScopedEvent() { cmd.endEvent(); }
};

} // namespace RHI

```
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