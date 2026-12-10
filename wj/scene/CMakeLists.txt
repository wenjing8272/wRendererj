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
        logger
    PRIVATE
        ktx
)

# 将KTX的链接库，拷贝到.exe文件所在目录，在调用KTX的函数时，如果做在目录没有他的链接库，就会报错
add_custom_command(TARGET Scene POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:ktx>
            $<TARGET_FILE_DIR:Scene>
)
