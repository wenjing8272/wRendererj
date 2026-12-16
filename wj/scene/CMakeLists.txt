add_library(Scene STATIC
    SceneManager.cpp
    Camera.cpp
)

target_include_directories(Scene
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(Scene
    PUBLIC
        glm::glm
        tinygltf
        stb
        shaders_common
        RHI
        Core
    PRIVATE
        ktx
)

# Copy the KTX DLL next to the exe; calling KTX functions fails if the DLL is missing there
add_custom_command(TARGET Scene POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:ktx>
            $<TARGET_FILE_DIR:Scene>
)
