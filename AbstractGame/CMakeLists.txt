set(ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Engine")
set(RENDER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Engine/Render")

# Создаем статическую библиотеку движка
add_library(EngineLib STATIC 
    "${ENGINE_DIR}/Structures.hpp"
    "${ENGINE_DIR}/Engine.cpp"
    "${RENDER_DIR}/Render.cpp"
    "${RENDER_DIR}/Window.hpp"
    "${RENDER_DIR}/Window.cpp"
    "${RENDER_DIR}/Devices.cpp"
    "${RENDER_DIR}/Devices.hpp"
)

# Указываем папки с заголовками (PUBLIC, чтобы игра тоже их видела)
target_include_directories(EngineLib PUBLIC 
    "${ENGINE_DIR}"
    "${RENDER_DIR}"
)

# Настраиваем стандарт C++20 для движка
set_property(TARGET EngineLib PROPERTY CXX_STANDARD 20)

# Подключаем Vulkan и GLFW к движку
find_package(Vulkan REQUIRED)
target_link_libraries(EngineLib PUBLIC glm glfw Vulkan::Vulkan)

# Создаем исполняемый файл игры из главного cpp-файла
add_executable(Game "AbstractGame.cpp")
set_property(TARGET Game PROPERTY CXX_STANDARD 20)

# Линкуем движок к игре
target_link_libraries(Game PRIVATE EngineLib)
