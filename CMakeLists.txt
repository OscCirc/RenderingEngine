cmake_minimum_required(VERSION 3.22)
project(OpenGLPractice LANGUAGES C CXX)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

set(GLFW_LIBRARY_TYPE STATIC CACHE STRING "" FORCE)

add_subdirectory(third_party/glfw)
add_subdirectory(third_party/glad)

# 静态编译 Assimp
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# 只构建库，关闭测试、工具和安装规则
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_VIEW OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

# 使用随源码附带的 zlib
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)

add_subdirectory(third_party/assimp)

add_library(glm INTERFACE)

target_include_directories(glm INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm"
)

file(GLOB_RECURSE RENDER_CORE_FILES CONFIGURE_DEPENDS
    "render_core/src/*.cpp" "render_core/src/*.h" "render_core/src/*.hpp"
    "render_core/include/*.h" "render_core/include/*.hpp"
)
add_library(RenderCore STATIC ${RENDER_CORE_FILES})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/render_core" FILES ${RENDER_CORE_FILES})
target_include_directories(RenderCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/render_core/include")
target_compile_features(RenderCore PUBLIC cxx_std_17)
target_link_libraries(RenderCore PUBLIC glad glm assimp::assimp)

file(GLOB_RECURSE VIEWER_FILES CONFIGURE_DEPENDS
    "viewer/*.cpp" "viewer/*.h" "viewer/*.hpp"
)
add_executable(OpenGLPractice ${VIEWER_FILES})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/viewer" FILES ${VIEWER_FILES})
target_link_libraries(OpenGLPractice PRIVATE RenderCore glfw)

target_compile_definitions(OpenGLPractice PRIVATE GLFW_INCLUDE_NONE)
target_compile_definitions(OpenGLPractice PRIVATE
    OPENGL_PRACTICE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
set_target_properties(OpenGLPractice PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

set_property(DIRECTORY PROPERTY
    VS_STARTUP_PROJECT OpenGLPractice
)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set_target_properties(OpenGLPractice RenderCore PROPERTIES FOLDER "")
set_target_properties(glfw glad assimp zlibstatic PROPERTIES FOLDER "ThirdParty")

# CMake 预定义目标和第三方辅助目标都归入 Build
set_property(GLOBAL PROPERTY PREDEFINED_TARGETS_FOLDER "Build")
foreach(helper IN ITEMS update_mappings UpdateAssimpLibsDebugSymbolsAndDLLs)
    if(TARGET ${helper})
        set_property(TARGET ${helper} PROPERTY FOLDER "Build")
    endif()
endforeach()
