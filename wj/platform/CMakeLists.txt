
add_library(Platform
	WindowManager.cpp
	Input.cpp
)

target_include_directories(Platform PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(Platform PUBLIC
	glfw
	RHI
)