# wRendererj

从零自建的 Vulkan 迷你渲染引擎（学习项目）

![DamagedHelmet](docs/screenshots/basicModelLoad.png)

## 特性

- **RHI 抽象**：应用层只依赖 `RHIDevice` / `RHICommandList` 两个纯虚接口，Vulkan 相关类型和库全部收在后端
- **句柄化资源**：`BufferHandle` / `TextureHandle` / `SamplerHandle` / `PipelineHandle`（index + generation）
- **延迟销毁**：资源销毁挂在图形时间线信号量上,资源的这一帧结束才销毁
- **现代 Vulkan**：dynamic rendering、synchronization2、timeline semaphore
- **Bindless 描述符**：`gFrame`（每帧 UBO）+ `gTextures[]` + `gSamplers[]` + `gMaterials`，设计见 [docs/Bindless-Layout.md](docs/Bindless-Layout.md)
- **glTF + PBR**：tinygltf 加载、stb 解码，staging buffer → device local
- **Slang 着色器**：构建时自动编译到 `build/Shaders/`
- **日志**：使用spdlog，并且在编译期控制信息类型（Debug 所有预设消息类型，Release 只留 WARN以上消息（WARN，FATAL，ERROR））

## 环境要求

- Windows 10/11 x64
- Visual Studio 2022（MSVC，C++20）
- CMake ≥ 3.22、Ninja
- 较新的 Vulkan SDK（需自带 `slangc`，构建时通过 `%VULKAN_SDK%` 查找）
- Git + Git LFS（`Asset/` 由 LFS 管理）

## 构建

```bash
# 首次拉取依赖和资产
git lfs install
git submodule update --init --recursive
git lfs pull

# 需要先在 VS 开发者命令行中执行，保证 cl.exe 在 PATH 上
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

也可以用 `CMakePresets.json`：VS 2022 直接“打开文件夹”，选择 `x64-debug`，产物在 `out/build/x64-debug/`。

构建过程会自动：
1. 用 `slangc` 编译 `wj/shaders/*.slang` → `build/Shaders/*.spv`
2. 生成着色器反射数据 `Common.json`
3. 把 `Asset/` 拷贝到可执行文件同级目录

## 运行

```bash
cd build
./wRendererj.exe
```

从 `build/` 目录运行（着色器和资产使用相对路径）。WASD 移动相机。

## 目录结构

```
wRendererj/
├─ CMakeLists.txt        # 全局配置、聚合子目录、链接主程序
├─ CMakePresets.json
├─ external/             # 第三方库
├─ wj/
│  ├─ core/              # Logger
│  ├─ platform/          # WindowManager、Input（GLFW 封装）
│  ├─ rhi/
│  │  ├─ include/        # 对外接口（PUBLIC）：RHITypes / RHIResource / RHIDevice / RHICommandList / DescriptorLayout
│  │  └─ Vulkan/         # 后端实现（PRIVATE）：VulkanRHIDevice / Context / Swapchain / FrameSync / ResourcesPool / Upload / PipelineCache / DeferredDeleter
│  ├─ scene/             # Camera、SceneManager（glTF 加载）
│  ├─ render/            # 渲染逻辑入口（目前的渲染逻辑都在main.cpp）
│  └─ shaders/           # Slang 源文件
├─ Asset/                # DamagedHelmet、Sponza
└─ docs/                 # 设计文档、开发日志
```

构建注意：`find_package(Vulkan)` 必须放在顶层 CMakeLists —— 在子目录里创建的导入 target 只对该目录可见。

## 文档

- [docs/RHI.md](docs/RHI.md) —— RHI 接口、后端职责划分、资源创建与帧流程
- [docs/Bindless-Layout.md](docs/Bindless-Layout.md) —— 描述符布局设计
- [docs/devlog.md](docs/devlog.md) —— 开发日志

## 第三方库

spdlog、glm、vk-bootstrap、VulkanMemoryAllocator、SPIRV-Reflect、stb、tinygltf、nlohmann/json、GLFW、KTX、Slang

