# Vulkan and third-party libs are defined in the root external/, only linked here
# RHI is a static library linked by the main executable in the root CMakeLists.txt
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
    include/RHIComputeCommandList.h
    include/RHICommandList.h
    include/RHITypes.h
    include/DescriptorLayout.h
    include/RHIResource.h
    include/RHIDebugUI.h
    ${PROJECT_SOURCE_DIR}/external/imgui/backends/imgui_impl_vulkan.cpp
)

# include/ holds the public interface
target_include_directories(RHI
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Vulkan
        ${PROJECT_SOURCE_DIR}/external/imgui/backends/imgui_impl_vulkan.h 
)

# Vulkan-related libs are used only inside the RHI implementation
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
