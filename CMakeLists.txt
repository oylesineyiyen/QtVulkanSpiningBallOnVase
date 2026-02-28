cmake_minimum_required(VERSION 3.16)
project(LveQtSunum LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Core Gui)
find_package(Vulkan REQUIRED)

qt_standard_project_setup()

set(LVE_SOURCES
    Lve/lve_model.cpp
    Lve/lve_model.hpp
    Lve/lve_pipeline.cpp
    Lve/lve_pipeline.hpp
    Lve/lve_camera.cpp
    Lve/lve_camera.hpp
    Lve/lve_device.cpp
    Lve/lve_device.hpp
    Lve/lve_descriptors.cpp
    Lve/lve_descriptors.hpp
    Lve/lve_buffer.cpp
    Lve/lve_buffer.hpp
)

qt_add_executable(LveQtSunum
    main.cpp
    ${LVE_SOURCES}
    Lve/lve_qt_renderer.hpp
    Lve/lve_qt_renderer.cpp
)

target_include_directories(LveQtSunum PRIVATE Lve)

set_target_properties(LveQtSunum PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

target_link_libraries(LveQtSunum PRIVATE
    Qt6::Core
    Qt6::Gui
    Vulkan::Vulkan
)

# Embed compiled SPIR-V shaders into the executable
qt_add_resources(LveQtSunum "shaders"
    PREFIX "/shaders"
    BASE "shaders"
    FILES
        shaders/simple_shader.vert.spv
        shaders/simple_shader.frag.spv
        shaders/point_light.vert.spv
        shaders/point_light.frag.spv
)


file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/models DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

target_include_directories(LveQtSunum PRIVATE
    Lve
    tinyobjloader
)

install(TARGETS LveQtSunum
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
