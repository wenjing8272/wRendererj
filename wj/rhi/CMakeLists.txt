# Vulkan 及第三方库在根 external/ 中定义，这里只链接
# RHI 为模块库，由顶层 CMakeLists.txt 里的主程序链接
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
    Vulkan/VulkanRHIDebugUI.cpp
    include/RHIDevice.h
    include/RHICommandList.h
    include/RHITypes.h
    include/DescriptorLayout.h
    include/RHIResource.h
    include/RHIDebugUI.h
    ${PROJECT_SOURCE_DIR}/external/imgui/backends/imgui_impl_vulkan.cpp
)

# include/ 放对外接口
target_include_directories(RHI
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Vulkan
        ${PROJECT_SOURCE_DIR}/external/imgui/backends/imgui_impl_vulkan.h 
)

# Vulkan 相关库只被 RHI 内部实现使用
target_link_libraries(RHI
    PUBLIC
        Core
        shaders_common
    PRIVATE
        Vulkan::Vulkan
        vk-bootstrap::vk-bootstrap
        vma
        spirv-reflect-static
        imgui
)

target_compile_definitions(RHI PRIVATE
    SHADER_DIR="${CMAKE_BINARY_DIR}/Shaders"
)
