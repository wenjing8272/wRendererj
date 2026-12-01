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
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Vulkan REQUIRED)

# 第三方库：external/ 在项目根目录，统一在这里定义，
add_subdirectory(external/vk-bootstrap)
add_subdirectory(external/glm)

set(SPIRV_REFLECT_STATIC_LIB ON CACHE BOOL "" FORCE)
set(SPIRV_REFLECT_EXECUTABLE OFF CACHE BOOL "" FORCE)
set(SPIRV_REFLECT_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(external/SPIRV-Reflect)

add_library(vma STATIC external/VMA/vk_mem_alloc.cpp)
target_include_directories(vma PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/external/vma)
target_link_libraries(vma PUBLIC Vulkan::Vulkan)

add_library(glfw STATIC IMPORTED)
set_target_properties(glfw PROPERTIES
    IMPORTED_LOCATION             ${CMAKE_CURRENT_SOURCE_DIR}/external/GLFW/glfw-3.5.1.bin.WIN64/lib-vc2022/glfw3.lib
    INTERFACE_INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR}/external/GLFW/glfw-3.5.1.bin.WIN64/include
)

# 源文件是 UTF-8且使用 LF 换行,MSVC 默认按系统代码页（中文系统为 GBK）
if (MSVC)
    add_compile_options(/utf-8)
endif()

# 先构建 RHI 模块,主程序链接它
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/src/Scene)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/src/RHI)

# 创建自己的目标
add_executable(${PROJECT_NAME}
    main.cpp
    src/Window/WindowManger.cpp
)
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/Scene
)
target_link_libraries(${PROJECT_NAME} PRIVATE
    RHI
    Scene
    glfw
)

# 编译着色器,输出到构建目录根下
set(test_shader "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/test.slang")
set(tt_shader "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/tt.slang")

if(NOT SLANGC_EXECUTABLE)
    find_program(SLANGC_EXECUTABLE slangc HINTS "${Vulkan_SDK_PATH}/bin" "$ENV{VULKAN_SDK}/bin")
endif()
if(NOT SLANGC_EXECUTABLE)
    message(FATAL_ERROR "failed to find slangc: please set slang executable")
endif()

# 查找 slangc（Vulkan SDK 自带）
find_program(SLANGC_EXECUTABLE
    NAMES slangc
    HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin"
    REQUIRED)

function(add_slang_shaders TARGET_NAME)
    cmake_parse_arguments(ARG "" "" "SOURCES;INCLUDE_DIRS" ${ARGN})
    if(NOT ARG_OUTPUT_DIR)
        set(ARG_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/Shaders")
    endif()

    set(INCLUDE_FLAGS)
    foreach(dir IN LISTS ARG_INCLUDE_DIRS)
        list(APPEND INCLUDE_FLAGS -I "${dir}")
    endforeach()

    set(OUTPUTS)
    foreach(src IN LISTS ARG_SOURCES)
        get_filename_component(abs  "${src}" ABSOLUTE)
        get_filename_component(name "${src}" NAME_WE)
        set(spv  "${ARG_OUTPUT_DIR}/${name}.spv")
        set(dep  "${ARG_OUTPUT_DIR}/${name}.d")

        add_custom_command(
            OUTPUT  "${spv}" 
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${ARG_OUTPUT_DIR}"
            COMMAND "${SLANGC_EXECUTABLE}" "${abs}"
                    -target spirv
                    ${INCLUDE_FLAGS}
                    -o "${spv}"
                    -depfile "${dep}"
            DEPENDS "${abs}"
            DEPFILE "${dep}"
            COMMENT "Slang: ${src} -> ${name}.spv + reflection"
            VERBATIM)

        list(APPEND OUTPUTS "${spv}")
    endforeach()

    add_custom_target(${TARGET_NAME} ALL DEPENDS ${OUTPUTS})
endfunction()

add_slang_shaders(Shaders
    SOURCES Shaders/test.slang
    INCLUDE_DIRS 
        ${CMAKE_CURRENT_SOURCE_DIR}/Shaders
        ${CMAKE_CURRENT_SOURCE_DIR}/Shaders/Common
)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/Shaders/Common.json

    COMMAND "${SLANGC_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/Common/Common.slang"
            -target spirv
            -skip-codegen
            -reflection-json "${CMAKE_CURRENT_BINARY_DIR}/Shaders/Common.json"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/Common/Common.slang"
    DEPFILE ${CMAKE_CURRENT_BINARY_DIR}/Shaders/Common.d
    COMMENT "Generating shader reflection data"
    VERBATIM
)
add_custom_target(ShadersReflection DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/Shaders/Common.json)

# 编译程序前先编译 shader
add_dependencies(${PROJECT_NAME} Shaders ShadersReflection) 
target_compile_definitions(${PROJECT_NAME} PRIVATE
    SHADER_DIR="${CMAKE_CURRENT_BINARY_DIR}/Shaders"
)

# 将KTX的链接库，拷贝到.exe文件所在目录，在调用KTX的函数时，如果做在目录没有他的链接库，就会报错
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:ktx>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
)

add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/Asset
            $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/Asset
    COMMENT "copy asset directory"
)