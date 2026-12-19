# CMakeList.txt: файл проекта CMake верхнего уровня; проведите глобальную конфигурацию
# и включите сюда подпроекты.

# Включение горячей перезагрузки для компиляторов MSVC, если поддерживается.
cmake_minimum_required(VERSION 3.25)

# Заставляем CMake использовать надежный JSON-формат зависимостей MSVC вместо парсинга русского вывода
set(CMAKE_DEPENDS_USE_COMPILER TRUE)

set(CMAKE_CXX_STANDARD 20) # Или 17
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/$<CONFIG>")
include(FetchContent)
project ("AbstractGame")

# Включите подпроекты
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Static build" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(glm)

add_subdirectory ("AbstractGame")
