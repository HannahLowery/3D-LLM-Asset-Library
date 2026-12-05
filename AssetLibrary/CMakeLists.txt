cmake_minimum_required(VERSION 3.20)

project(AssetLibrary LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The rendering engine (camera, models, meshes, textures, shaders, gizmos).
# The window and UI come from the Qt app in ../QT, which links this library.
# The old GLFW window (src/mainGraphics.cpp) is no longer built.

if(APPLE AND EXISTS /opt/homebrew)
    list(APPEND CMAKE_PREFIX_PATH /opt/homebrew)
endif()
find_package(assimp REQUIRED)

add_library(AssetEngine STATIC
    src/glad.c
    src/shaderClass.cpp
    src/VAO.cpp
    src/VBO.cpp
    src/EBO.cpp
    src/Texture.cpp
    src/Camera.cpp
    src/stb.cpp
    src/Mesh.cpp
    src/Model.cpp
    src/Gizmos.cpp
)

target_include_directories(AssetEngine PUBLIC
    ${PROJECT_SOURCE_DIR}/libraries/include
    ${PROJECT_SOURCE_DIR}/Header
)

target_compile_definitions(AssetEngine PUBLIC GLM_ENABLE_EXPERIMENTAL)

target_link_libraries(AssetEngine PUBLIC assimp::assimp)
if(APPLE)
    target_link_libraries(AssetEngine PUBLIC "-framework OpenGL")
endif()

# Folder with the shaders, for the app to embed
set(ASSET_ENGINE_SHADER_DIR ${PROJECT_SOURCE_DIR}/Resources/Shaders CACHE INTERNAL "")
