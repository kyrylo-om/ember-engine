# Dear ImGui, the GUI library of the debug tools, downloaded on the first configure. Only debug
# uses it (see engine/README.md).
#
# The docking releases are needed, because only they can open windows outside the game window.
# Raylib supports a single window, so ImGui opens the others itself with the GLFW that is
# bundled in Raylib. Must be included after raylib.cmake.
include(FetchContent)

FetchContent_Declare(imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1-docking.tar.gz
    URL_HASH SHA256=055a0b9023905e7ad9c0852706a7b19ca4cc8a34e56f4b25732edb9d8efda961
    SYSTEM
    EXCLUDE_FROM_ALL
)
# ImGui has no CMake files, so this only downloads it.
FetchContent_MakeAvailable(imgui)

add_library(ember_imgui STATIC
    "${imgui_SOURCE_DIR}/imgui.cpp"
    "${imgui_SOURCE_DIR}/imgui_draw.cpp"
    "${imgui_SOURCE_DIR}/imgui_tables.cpp"
    "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp"
)
target_include_directories(ember_imgui SYSTEM PUBLIC
    "${imgui_SOURCE_DIR}"
    "${imgui_SOURCE_DIR}/backends"
    "${raylib_SOURCE_DIR}/src/external/glfw/include"
)
target_link_libraries(ember_imgui PUBLIC raylib)
