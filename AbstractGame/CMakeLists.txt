set(ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Engine")
set(INPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Engine/Input")
set(RENDER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Engine/Render")


# Создаем статическую библиотеку движка
add_library(EngineLib STATIC 
    "${ENGINE_DIR}/Libs/stb_image.h"
    "${ENGINE_DIR}/Structures.hpp"
    "${ENGINE_DIR}/Engine.cpp"
    "${ENGINE_DIR}/Engine.hpp"
    "${RENDER_DIR}/Render.cpp"
    "${RENDER_DIR}/Render.hpp"
    "${RENDER_DIR}/Window.hpp"
    "${RENDER_DIR}/Window.cpp"
    "${RENDER_DIR}/Devices.cpp"
    "${RENDER_DIR}/Devices.hpp"
    "${INPUT_DIR}/Input.hpp"
    "${INPUT_DIR}/Input.cpp"
)


# Указываем папки с заголовками (PUBLIC, чтобы игра тоже их видела)
target_include_directories(EngineLib PUBLIC 
    "${ENGINE_DIR}"
    "${ENGINE_DIR}/Libs"
    "${RENDER_DIR}"
    "${INPUT_DIR}"
)

# Настраиваем стандарт C++20 для движка
set_property(TARGET EngineLib PROPERTY CXX_STANDARD 20)

# Подключаем Vulkan и GLFW к движку
find_package(Vulkan REQUIRED)
target_link_libraries(EngineLib PUBLIC glm glfw Vulkan::Vulkan)

# Создаем исполняемый файл игры из главного cpp-файла
add_executable(Game "AbstractGame.cpp")
set_property(TARGET Game PROPERTY CXX_STANDARD 20)
set_target_properties(Game PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")

find_program(GLSLC_EXECUTABLE glslc HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin" REQUIRED)

# Собираем все шейдеры из Engine/Render/Shaders
file(GLOB_RECURSE SHADER_SOURCES CONFIGURE_DEPENDS
    "${RENDER_DIR}/Shaders/*.vert"
    "${RENDER_DIR}/Shaders/*.frag"
    "${RENDER_DIR}/Shaders/*.comp"
    "${RENDER_DIR}/Shaders/*.geom"
    "${RENDER_DIR}/Shaders/*.tesc"
    "${RENDER_DIR}/Shaders/*.tese"
)

add_custom_command(TARGET Game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${RENDER_DIR}/Assets/" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Assets")

# Список должен быть изначально ПУСТЫМ
set(SPIRV_BINARY_FILES "")

foreach(SHADER ${SHADER_SOURCES})
    file(RELATIVE_PATH REL_PATH "${RENDER_DIR}/Shaders" "${SHADER}")
    
    # $<CONFIG> автоматически превратится в Debug или Release
   set(SPIRV "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Shaders/${REL_PATH}.spv")
    set(SPIRV_DIR "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<CONFIG>/Shaders")

    add_custom_command(
        OUTPUT "${SPIRV}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SPIRV_DIR}"
        COMMAND "${GLSLC_EXECUTABLE}" "${SHADER}" -o "${SPIRV}"
        DEPENDS "${SHADER}"
        COMMENT "Compiling shader ${REL_PATH}"
        VERBATIM
    )
    list(APPEND SPIRV_BINARY_FILES "${SPIRV}")
endforeach()

# Создаем цель и привязываем к библиотеке движка
add_custom_target(Shaders DEPENDS ${SPIRV_BINARY_FILES})
add_dependencies(EngineLib Shaders)

# Линкуем движок к игре
target_link_libraries(Game PRIVATE EngineLib)

