add_subdirectory(spdlog)

# Vulkan相关的外部库
add_subdirectory(vk-bootstrap)

set(SPIRV_REFLECT_STATIC_LIB ON CACHE BOOL "" FORCE)
set(SPIRV_REFLECT_EXECUTABLE OFF CACHE BOOL "" FORCE)
set(SPIRV_REFLECT_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(SPIRV-Reflect)

# VMA 仅头文件，实现由 wj/rhi/Vulkan/VMAImpl.cpp 提供
add_library(vma INTERFACE)
target_include_directories(vma INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/VMA/include)
target_link_libraries(vma INTERFACE Vulkan::Vulkan)

add_library(imgui STATIC
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_widgets.cpp
    imgui/imgui_tables.cpp
)
target_include_directories(imgui INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/imgui
    ${CMAKE_CURRENT_SOURCE_DIR}/imgui/backends
)


# nlohmann/json
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/json/single_include)

# 外部矩阵向量库
add_subdirectory(glm)

# 外部模型加载，图片加载库
add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/stb)

# tinygltf 自带 json.hpp / stb_image.h，quoted include 优先使用自身副本
add_library(tinygltf STATIC tinyglTFloader/tiny_gltf.cc)
target_include_directories(tinygltf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/tinyglTFloader)
target_link_libraries(tinygltf PUBLIC stb)
target_compile_definitions(tinygltf PUBLIC TINYGLTF_NO_STB_IMAGE_WRITE)

add_library(ktx SHARED IMPORTED GLOBAL)
set_target_properties(ktx PROPERTIES
    IMPORTED_IMPLIB             "${CMAKE_CURRENT_SOURCE_DIR}/KTX/lib/ktx.lib"
    IMPORTED_LOCATION           "${CMAKE_CURRENT_SOURCE_DIR}/KTX/bin/ktx.dll"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/KTX/include"
)

# 窗口库
add_library(glfw INTERFACE)
target_include_directories(glfw SYSTEM INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/GLFW/glfw-3.5.1.bin.WIN64/include
)
target_link_libraries(glfw INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/GLFW/glfw-3.5.1.bin.WIN64/lib-vc2022/glfw3.lib
)
