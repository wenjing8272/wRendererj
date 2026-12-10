# 开发日志

## 2026-12-10 工程结构重组

基础 RHI 封装、模型加载、bindless 贴图跑通之后，对目录和构建做了一轮整理

**目录**

```
wRendererj/
├─ CMakeLists.txt          # 只做全局配置、聚合子目录、链接主程序
├─ external/               # 全部第三方库（submodule / 预编译包）
├─ wj/
│  ├─ core/                # Logger
│  ├─ platform/            # 窗口、输入（GLFW 封装）
│  ├─ rhi/                 # 平台无关接口 + Vulkan 后端
│  ├─ scene/               # Camera、SceneManager
│  └─ shaders/             # Slang 源文件 + 编译规则
├─ Asset/                  # DamagedHelmet、Sponza（Git LFS）
└─ docs/
```

**着色器编译独立**：shader 编译函数和 target 从根 CMakeLists 挪到 `wj/shaders/CMakeLists.txt`，产物仍输出到 `build/Shaders/`（RHI 的 `SHADER_DIR` 宏依赖该路径）

`find_package(Vulkan)` 放在子目录里创建的是目录作用域导入 target，兄弟目录 `wj/rhi` 链接 `Vulkan::Vulkan` 会报 target not found，必须放顶层
![模型贴图加载](screenshots/basicModelLoad.png)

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