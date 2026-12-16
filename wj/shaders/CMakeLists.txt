# Shader build target; outputs go to <build>/Shaders/
# Locate slangc (bundled with the Vulkan SDK)
find_program(SLANGC_EXECUTABLE
    NAMES slangc
    HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin"
    REQUIRED)

function(add_slang_shaders TARGET_NAME)
    cmake_parse_arguments(ARG "" "" "SOURCES;INCLUDE_DIRS" ${ARGN})

    set(INCLUDE_FLAGS)
    foreach(dir IN LISTS ARG_INCLUDE_DIRS)
        list(APPEND INCLUDE_FLAGS -I "${dir}")
    endforeach()

    set(OUTPUTS)
    foreach(src IN LISTS ARG_SOURCES)
        get_filename_component(abs  "${src}" ABSOLUTE)
        get_filename_component(name "${src}" NAME_WE)
        set(spv  "${CMAKE_BINARY_DIR}/Shaders/${name}.spv")
        set(dep  "${CMAKE_BINARY_DIR}/Shaders/${name}.d")

        add_custom_command(
            OUTPUT  "${spv}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/Shaders"
            COMMAND "${SLANGC_EXECUTABLE}" "${abs}"
                    -target spirv
                    ${INCLUDE_FLAGS}
                    -o "${spv}"
                    -depfile "${dep}"
            DEPENDS "${abs}"
            DEPFILE "${dep}"
            COMMENT "Slang: ${src} -> ${name}.spv"
            VERBATIM)

        list(APPEND OUTPUTS "${spv}")
    endforeach()

    add_custom_target(${TARGET_NAME} ALL DEPENDS ${OUTPUTS})
endfunction()

# Shared shader headers (Common.h etc.), used by both C++ and shaders
add_library(shaders_common INTERFACE)
target_include_directories(shaders_common INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Common
)

add_slang_shaders(Shaders
    SOURCES test.slang
    INCLUDE_DIRS
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/Common
)
