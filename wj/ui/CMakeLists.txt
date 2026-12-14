
add_library(UI STATIC
    UI.cpp
    ${PROJECT_SOURCE_DIR}/external/imgui/backends/imgui_impl_glfw.cpp
)

target_include_directories(UI PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(UI 
PUBLIC 
    imgui
PRIVATE
    glfw
    RHI
    Platform
    Core
)
