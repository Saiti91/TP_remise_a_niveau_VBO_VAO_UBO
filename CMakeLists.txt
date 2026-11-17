cmake_minimum_required(VERSION 3.20)
project(TP_VBO_VAO_UBO CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# GLFW, GLEW et glm sont telecharges automatiquement au premier "Reload CMake Project"
# (meme methode que le projet OpenGL_101 du cours).
include(FetchContent)
# CMake 4 (celui de CLion) refuse les CMakeLists qui demandent une version < 3.5,
# comme celui de glew-cmake. Cette ligne lui demande de les accepter quand meme.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(glew-cmake_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ONLY_LIBS ON CACHE BOOL "" FORCE)
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git            GIT_TAG 3.4)
FetchContent_Declare(glew GIT_REPOSITORY https://github.com/Perlmint/glew-cmake.git  GIT_TAG glew-cmake-2.2.0)
FetchContent_Declare(glm  GIT_REPOSITORY https://github.com/g-truc/glm.git           GIT_TAG 1.0.1)
FetchContent_MakeAvailable(glfw glew glm)

find_package(OpenGL REQUIRED)

add_executable(TP_VBO_VAO_UBO
    src/main.cpp
    common/GLShader.cpp
)
target_include_directories(TP_VBO_VAO_UBO PRIVATE common)
target_link_libraries(TP_VBO_VAO_UBO PRIVATE glfw libglew_static glm::glm OpenGL::GL)

target_compile_definitions(TP_VBO_VAO_UBO PRIVATE GLEW_STATIC)

# Copie du dossier shaders/ a cote de l'executable (dans cmake-build-debug),
# a chaque compilation. Le programme les ouvre avec le chemin court "shaders/...".
# (Un chemin complet ne marche pas ici : sous Windows, std::ifstream n'ouvre pas
#  un chemin qui contient un accent, comme le "a" de "remise a niveau".)
add_custom_target(copy_shaders ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/shaders
            $<TARGET_FILE_DIR:TP_VBO_VAO_UBO>/shaders
)
add_dependencies(TP_VBO_VAO_UBO copy_shaders)
