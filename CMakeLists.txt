cmake_minimum_required(VERSION 3.14)
project(SuperSnippet LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Directorio de salida para los binarios
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# FetchContent para gestionar dependencias
include(FetchContent)

# 1. Dear ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui
    GIT_TAG        docking # Usar la rama docking para mejores features
)
FetchContent_MakeAvailable(imgui)

# 2. SQLite3 (Usamos un wrapper simple o el código fuente directo)
# Para simplificar, descargaremos la amalgama de SQLite
FetchContent_Declare(
    sqlite3
    URL https://www.sqlite.org/2023/sqlite-amalgamation-3420000.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(sqlite3)

# Archivos fuente
file(GLOB_RECURSE SOURCES 
    "src/*.cpp" 
    "src/*.h"
)

# Definir el ejecutable
add_executable(SuperSnippet ${SOURCES} SuperSnippet.rc)

# Configuración específica de Windows
if(WIN32)
    # Backend de ImGui para Windows (Win32 + DirectX11)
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

    # Librerías del sistema necesarias
    target_link_libraries(SuperSnippet d3d11.lib d3dcompiler.lib dwmapi.lib)
    
    # Definiciones para usar Unicode y evitar warning de seguridad
    target_compile_definitions(SuperSnippet PRIVATE 
        UNICODE 
        _UNICODE 
        _CRT_SECURE_NO_WARNINGS
    )

    # Ocultar consola en modo Release
    # Ocultar consola (Subsistema Windows)
    set_target_properties(SuperSnippet PROPERTIES WIN32_EXECUTABLE ON)
else()
    message(WARNING "Esta aplicación está diseñada para Windows. La compilación en Linux puede requerir ajustes masivos o no funcionar.")
endif()

# Inclusion directories
target_include_directories(SuperSnippet PRIVATE 
    src 
    ${imgui_SOURCE_DIR} 
    ${imgui_SOURCE_DIR}/backends
    ${sqlite3_SOURCE_DIR}
)

# Linkar SQLite (si se compila como librería separa, si no, hay que añadir el .c a sources)
# Como fetchcontent de sqlite URL suele solo bajar sources, añadimos el .c manualmente al target si fetchcontent no define target
if(NOT TARGET sqlite3)
    target_sources(SuperSnippet PRIVATE ${sqlite3_SOURCE_DIR}/sqlite3.c)
endif()
