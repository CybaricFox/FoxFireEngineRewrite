set(PLUGIN_NAME Vulkan_Renderer)

find_package(Vulkan REQUIRED)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/modules/*.cpp)

add_library(${PLUGIN_NAME} MODULE src/VulkanMain.cpp src/PluginEntry.cpp ${SOURCES})

target_link_libraries(${PLUGIN_NAME} PRIVATE FoxFire_Engine Vulkan::Vulkan)

target_include_directories(${PLUGIN_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_target_properties(${PLUGIN_NAME} PROPERTIES
        PREFIX ""
        RUNTIME_OUTPUT_DIRECTORY "${FOXFIRE_OUTPUT_DIR}/Plugins"
        LIBRARY_OUTPUT_DIRECTORY "${FOXFIRE_OUTPUT_DIR}/Plugins"
)