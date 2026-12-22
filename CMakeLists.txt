cmake_minimum_required(VERSION 4.0)

project(FoxFire_Engine VERSION 0.0.1)

set(CMAKE_CXX_STANDARD 26)

set(FOXFIRE_OUTPUT_DIR ${CMAKE_BINARY_DIR}/Instance)

#Build Tools
add_subdirectory(Tools)

#Build engine
add_subdirectory(Engine)

#Build all plugins
add_subdirectory(Plugins/Sandbox_Library)
add_subdirectory(Plugins/Vulkan_Renderer)

#Build Sandbox
add_subdirectory(Sandbox)