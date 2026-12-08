add_library(Scene STATIC
    SceneManager.cpp
    external/tinyglTFloader/tiny_gltf.cpp   
    Camera.cpp
)

# KTX 是 DLL：ktx.lib 是导入库，ktx.dll 是本体
add_library(ktx SHARED IMPORTED GLOBAL)
set_target_properties(ktx PROPERTIES
    IMPORTED_IMPLIB            "${CMAKE_CURRENT_SOURCE_DIR}/external/KTX/lib/ktx.lib"
    IMPORTED_LOCATION          "${CMAKE_CURRENT_SOURCE_DIR}/external/KTX/bin/ktx.dll"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/external/KTX/include"
)
add_subdirectory(external/glm)

target_include_directories(Scene
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../Shaders/Common"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/external/tinyglTFloader"
        "${CMAKE_CURRENT_SOURCE_DIR}/external/stb"
)

target_compile_definitions(Scene PRIVATE
    TINYGLTF_NO_STB_IMAGE_WRITE
)

target_link_libraries(Scene
    PUBLIC
        glm::glm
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