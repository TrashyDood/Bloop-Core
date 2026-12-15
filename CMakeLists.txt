cmake_minimum_required(VERSION 3.25)

project(Engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_ENGINE "Build the engine library" ON)
option(BUILD_GRAPHICS "Build the graphics library" ON)
option(BUILD_IMGUI "Build Dear ImGui alongside Graphics" ON)
option(BUILD_EDITOR "Build the editor library" ON)

# DEPENDENCIES
include(FetchContent)
FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG        v3.5.1
)
FetchContent_MakeAvailable(tomlplusplus)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glm)

if(BUILD_GRAPHICS)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glfw)

    FetchContent_Declare(
        stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG        f1c79c02822848a9bed4315b12c8c8f3761e1296
    )
    FetchContent_MakeAvailable(stb)
endif()

if(BUILD_GRAPHICS AND BUILD_IMGUI)
    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG        docking
    )
    FetchContent_MakeAvailable(imgui)

    set(IMGUIZMO_BUILD_EXAMPLE OFF)
    FetchContent_Declare(
        imguizmo
        GIT_REPOSITORY https://github.com/CedricGuillemet/ImGuizmo.git
        GIT_TAG        master
    )
    FetchContent_MakeAvailable(imguizmo)
endif()
# /DEPENDENCIES

# TOOLS
file(GLOB TOOLS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Modules/Tools/src/*.cpp"
)
add_library(Tools STATIC ${TOOLS_SOURCES})
target_include_directories(Tools PUBLIC
    Modules/Tools/include
)
target_compile_definitions(Tools PUBLIC LOGGING_ENABLED)

if(WIN32)
    target_link_libraries(Tools PUBLIC winmm)
endif()
# /TOOLS

# SHARED
file(GLOB SHARED_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Modules/Shared/src/*.cpp"
)
add_library(Shared STATIC ${SHARED_SOURCES})
target_include_directories(Shared PUBLIC
    Modules/Shared/include
)
target_link_libraries(Shared PUBLIC Tools glm::glm)
# /SHARED

# ENGINE
if(BUILD_ENGINE)
    file(GLOB ENGINE_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Modules/Engine/src/*.cpp"
    )
    add_library(Engine STATIC ${ENGINE_SOURCES})
    target_include_directories(Engine PUBLIC Modules/Engine/include)

    target_link_libraries(Engine PUBLIC Shared tomlplusplus::tomlplusplus)
    target_compile_definitions(Engine PUBLIC
        ENGINE_ENABLED
    )
endif()
#/ENGINE

# GRAPHICS
if(BUILD_GRAPHICS)
    foreach(ASSET_DIR IN ITEMS shaders models textures)
        set(ASSET_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/content/${ASSET_DIR}")
        set(ASSET_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/content/${ASSET_DIR}")
        file(GLOB_RECURSE ASSET_FILES CONFIGURE_DEPENDS LIST_DIRECTORIES false
            "${ASSET_SOURCE_DIR}/*"
        )
        file(REMOVE_RECURSE "${ASSET_OUTPUT_DIR}")
        file(COPY "${ASSET_SOURCE_DIR}" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/content")
    endforeach()

    file(GLOB_RECURSE GRAPHICS_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Modules/Graphics/src/*.cpp"
    )

    add_library(Graphics STATIC
        ${GRAPHICS_SOURCES}
        Modules/third_party/glad/src/gl.c
    )
    target_include_directories(Graphics PUBLIC
        Modules/Graphics/include
        Modules/Graphics/include/Resources
        Modules/third_party/glad/include
    )
    target_include_directories(Graphics PRIVATE "${stb_SOURCE_DIR}")
    target_link_libraries(Graphics PUBLIC
        Shared
        glfw
        glm::glm
    )
    target_compile_definitions(Graphics PUBLIC
        GRAPHICS_ENABLED
    )

    if(WIN32)
        target_link_libraries(Graphics PUBLIC opengl32 gdi32)
    endif()

    if(BUILD_IMGUI)
        target_compile_definitions(Graphics PRIVATE IMGUI_ENABLED)

        add_library(ImGui STATIC
            ${imgui_SOURCE_DIR}/imgui.cpp
            ${imgui_SOURCE_DIR}/imgui_draw.cpp
            ${imgui_SOURCE_DIR}/imgui_tables.cpp
            ${imgui_SOURCE_DIR}/imgui_widgets.cpp
            ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
            ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
        )
        target_include_directories(ImGui PUBLIC
            ${imgui_SOURCE_DIR}
            ${imgui_SOURCE_DIR}/backends
        )
        target_link_libraries(ImGui PUBLIC glfw)
        target_link_libraries(Graphics PRIVATE ImGui)
        target_link_libraries(imguizmo PUBLIC ImGui)
    endif()
endif()
# /GRAPHICS

# EDITOR
if(BUILD_EDITOR AND BUILD_ENGINE AND BUILD_GRAPHICS AND BUILD_IMGUI)
    file(GLOB_RECURSE EDITOR_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Modules/Editor/src/*.cpp"
    )

    add_library(Editor STATIC ${EDITOR_SOURCES})
    target_include_directories(Editor PUBLIC Modules/Editor/include)
    target_link_libraries(Editor PUBLIC Engine Graphics ImGui)
    target_compile_definitions(Editor PUBLIC EDITOR_ENABLED IMGUI_ENABLED)

endif()
# /EDITOR

# DEMO
if(TARGET Editor)
    add_executable(EngineDemo
        Application/main.cpp
    )
    target_link_libraries(EngineDemo PRIVATE Editor)

    if(MINGW)
        target_link_options(EngineDemo PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()
# /DEMO