cmake_minimum_required(VERSION 3.14)
project(SuperSnippet LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Output directory for binaries
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# FetchContent to manage dependencies
include(FetchContent)

# 1. Dear ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui
    GIT_TAG        docking # Use docking branch for better features
)
FetchContent_MakeAvailable(imgui)

# 2. SQLite3 (Using the amalgamation source)
# To simplify, we download the SQLite amalgamation zip
FetchContent_Declare(
    sqlite3
    URL https://www.sqlite.org/2023/sqlite-amalgamation-3420000.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(sqlite3)

# Source files
file(GLOB_RECURSE SOURCES 
    "src/*.cpp" 
    "src/*.h"
)

# Define executable
add_executable(SuperSnippet ${SOURCES} SuperSnippet.rc)

# Windows-specific configuration
if(WIN32)
    # ImGui Backend for Windows (Win32 + DirectX11)
    target_sources(SuperSnippet PRIVATE
        ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.h
        ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.h
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    )

    # Link necessary system libraries
    target_link_libraries(SuperSnippet d3d11.lib d3dcompiler.lib dwmapi.lib)
    
    # Definitions to use Unicode and avoid security warnings
    target_compile_definitions(SuperSnippet PRIVATE 
        UNICODE 
        _UNICODE 
        _CRT_SECURE_NO_WARNINGS
    )

    # Hide console in Release mode (Windows Subsystem)
    set_target_properties(SuperSnippet PROPERTIES WIN32_EXECUTABLE ON)
else()
    message(WARNING "This application is designed for Windows. Linux compilation may require massive adjustments or may not work.")
endif()

# Inclusion directories
target_include_directories(SuperSnippet PRIVATE 
    src 
    ${imgui_SOURCE_DIR} 
    ${imgui_SOURCE_DIR}/backends
    ${sqlite3_SOURCE_DIR}
)

# Link SQLite (if compiled as a separate lib, otherwise add .c to sources)
# Since sqlite URL FetchContent usually downloads sources only, we add sqlite3.c manually if target is not defined
if(NOT TARGET sqlite3)
    target_sources(SuperSnippet PRIVATE ${sqlite3_SOURCE_DIR}/sqlite3.c)
endif()
