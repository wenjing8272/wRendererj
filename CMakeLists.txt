# CMakeList.txt: 顶层 CMake 项目文件，在此处执行全局配置
# 并包含子项目。
#
cmake_minimum_required (VERSION 3.22) # external/vk-bootstrap 要求 3.22

# 如果支持，请为 MSVC 编译器启用热重载。
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("wRendererj")

# 源文件是 UTF-8且使用 LF 换行,MSVC 默认按系统代码页（中文系统为 GBK）
if (MSVC)
    add_compile_options(/utf-8)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 日志编译期级别:Debug 全开(含 DEBUG),Release 只留 WARN 及以上。
add_compile_definitions(
    $<$<CONFIG:Debug>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_DEBUG>
    $<$<CONFIG:Release>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_WARN>
)

# Vulkan 的导入 target 在子目录中创建时只对该目录可见，必须在顶层查找
find_package(Vulkan REQUIRED)

add_subdirectory(external)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/wj/core)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/wj/platform)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/wj/scene)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/wj/rhi)
# 着色器编译规则在 wj/shaders/CMakeLists.txt 中，产物输出到 <build>/Shaders/
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/wj/shaders)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/wj/render)

# 创建自己的目标
add_executable(${PROJECT_NAME}
    main.cpp
)
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/wj
)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Core
    Platform
    RHI
    Render
    Scene
)

if (MSVC)
    target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE /W4 /permissive-)
else()
    target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE -Wall -Wextra -Wshadow)
endif()

# 编译程序前先编译 shader
add_dependencies(${PROJECT_NAME} Shaders ShadersReflection)

add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/Asset
            $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/Asset
    COMMENT "copy asset directory"
)
