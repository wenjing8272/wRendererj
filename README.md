# 基于Vulkan的封装的RHI单后端实现

## 文件结构
	wRendererj

## 封装Vulkan的API，封装Window
	1.资源统一对外提供句柄
	2.尽可能简单的接口
	3.底层的API单独构建成一个模块编译，减少模块间的耦合

## Scene

## Shader与资源间的管理方案
	思路见 [docs/Bindless-Layout.md](docs/Bindless-Layout.md)

## RHI层
    对Vulkan的封装，提供简单的接口，资源句柄化，减少模块间耦合
    详细见 [docs/RHIDesign.md](docs/RHIDesign.md)

```
 ├─wRendererj
    │  .gitignore
    │  .gitmodules
    │  CMakeLists.txt
    │  CMakePresets.json
    │  main.cpp
    │  README.md
    │  
    │  ├─Asset(资产文件夹)
    │  │  ├─DamagedHelmet
    │  │  │
    │  │  └─Sponza
    │
    ├─docs (项目文档文件夹)
    │      Bindless-Layout.md
    │
    ├─external
    │
    │
    ├─Shaders(着色器文件夹)
    │  │  test.slang
    │  │  test_shader.json
    │  │  test_shader.spv
    │  │  tt.slang
    │  │
    │  └─Common(公共着色器配置文件夹)
    │          Common.slang
    │
    └─src()
        ├─RHI(底层API接口代码)
        │  │  CMakeLists.txt
        │  │  Log.h
        │  │  Types.h
        │  │
        │  └─Vulkan
        │
        ├─Scene(场景管理代码)
        │  │  CMakeLists.txt
        │  │  SceneManager.cpp
        │  │  SceneManager.h
        │  │
        │  └─external
        │
        └─Window(窗口管理代码)
                WindowManger.cpp
                WindowManger.h
```