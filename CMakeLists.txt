cmake_minimum_required(VERSION 3.20)
project(ffpanel CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.9)
FetchContent_MakeAvailable(imgui)

add_executable(ffpanel WIN32
    main.cpp features.cpp menu.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp)

target_include_directories(ffpanel PRIVATE ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_compile_options(ffpanel PRIVATE /W4 /permissive- $<$<CONFIG:Release>:/O2 /GL>)
target_link_options(ffpanel PRIVATE $<$<CONFIG:Release>:/LTCG>)
target_link_libraries(ffpanel PRIVATE user32 gdi32 dwmapi psapi bcrypt shell32 d3d11 dxgi)
