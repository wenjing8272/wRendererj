# Vulkan 及第三方库在根 external/ 中定义，这里只链接
# RHI 是模块库，由顶层 CMakeLists.txt 里的主程序链接
add_library(RHI STATIC
    Vulkan/Device.cpp
    Vulkan/Swapchain.cpp
    Vulkan/RenderContext.cpp
    Vulkan/FrameSync.cpp
    Vulkan/CommandList.cpp
    Vulkan/ResourcesPool.cpp
    Vulkan/Common.cpp
    Vulkan/Upload.cpp
    Vulkan/PipelineCache.cpp
    Vulkan/DeferredDeleter.cpp
    Vulkan/VMAImpl.cpp
    Vulkan/VulkanRHIDevice.cpp
    Vulkan/VulkanRHICommandList.cpp
    RHIDevice.h
    RHIResource.h
)

target_include_directories(RHI PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(RHI PUBLIC
    Vulkan::Vulkan
    vk-bootstrap::vk-bootstrap
    vma
    spirv-reflect-static
    Core
)

target_compile_definitions(RHI PRIVATE
    SHADER_DIR="${CMAKE_BINARY_DIR}/Shaders"
)
