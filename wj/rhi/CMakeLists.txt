# Vulkan 及第三方库在根 external/ 中定义，这里只链接
# RHI 是模块库，由顶层 CMakeLists.txt 里的主程序链接
add_library(RHI STATIC
    Vulkan/VulkanRHICommon.cpp
    Vulkan/VulkanRHIVMAImpl.cpp
    Vulkan/VulkanRHIDevice.cpp
    Vulkan/VulkanRHICommandList.cpp
    Vulkan/VulkanRHIDeviceContext.cpp
    Vulkan/VulkanRHISwapchain.cpp
    Vulkan/VulkanRHIFrameSync.cpp
    Vulkan/VulkanRHIResourcesPool.cpp
    Vulkan/VulkanRHIPipelineCache.cpp
    Vulkan/VulkanRHIUpload.cpp
    Vulkan/VulkanRHIDeferredDeleter.cpp
    include/RHIDevice.h
    include/RHICommandList.h
    include/RHITypes.h
    include/DescriptorLayout.h
    include/RHIResource.h
)

# include/ 是对外接口，公开给依赖方；后端私有头不导出
target_include_directories(RHI
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Vulkan
)

# Vulkan 相关库只被 RHI 内部实现使用，不向依赖方传递
target_link_libraries(RHI
    PUBLIC
        Core
    PRIVATE
        Vulkan::Vulkan
        vk-bootstrap::vk-bootstrap
        vma
        spirv-reflect-static
)

target_compile_definitions(RHI PRIVATE
    SHADER_DIR="${CMAKE_BINARY_DIR}/Shaders"
)
