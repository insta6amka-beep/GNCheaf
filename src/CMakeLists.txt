cmake_minimum_required(VERSION 3.20)
project(GmCheat LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(ROOT  ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(IMGUI ${ROOT}/vendor/imgui)
set(MH    ${ROOT}/vendor/minhook)

add_library(GmCheat SHARED
	dllmain.cpp
	overlay.cpp
	${IMGUI}/imgui.cpp
	${IMGUI}/imgui_draw.cpp
	${IMGUI}/imgui_tables.cpp
	${IMGUI}/imgui_widgets.cpp
	${IMGUI}/backends/imgui_impl_dx9.cpp
	${IMGUI}/backends/imgui_impl_win32.cpp
	${MH}/src/hook.c
	${MH}/src/trampoline.c
	${MH}/src/buffer.c
	${MH}/src/table.c
	${MH}/src/hde/hde32.c
	${MH}/src/hde/hde64.c
)

target_include_directories(GmCheat PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	${IMGUI}
	${IMGUI}/backends
	${MH}/include
)

target_compile_definitions(GmCheat PRIVATE
	MINHOOK_STATIC
	IMGUI_DEFINE_MATH_OPERATORS
	IMGUI_IMPL_WIN32_DISABLE_GAMEPAD
)

target_link_libraries(GmCheat PRIVATE d3d9 user32 gdi32)
set_target_properties(GmCheat PROPERTIES OUTPUT_NAME "GmCheat")

add_custom_command(TARGET GmCheat POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		${ROOT}/gmcheat.lua $<TARGET_FILE_DIR:GmCheat>/gmcheat.lua)
