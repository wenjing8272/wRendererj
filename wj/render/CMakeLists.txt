
add_library(Render
	Renderer.cpp
	TestPass.cpp
)

target_include_directories(Render PUBLIC 
	${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(Render PUBLIC
	RHI
	Scene
	Core
	shaders_common
	UI
)