cmake_minimum_required(VERSION 3.25)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(RendererCheckTools)
    renderer_check_build_tools()
endif()

project(Renderer LANGUAGES C CXX)

# ---- Options -----------------------------------------------------------------

option(RENDERER_STRICT "Warnings as errors and clang-tidy in Debug" ${PROJECT_IS_TOP_LEVEL})
option(BUILD_TESTING "Build the unit tests" OFF)
option(ENABLE_ASAN "Build with ASan and UBSan" OFF)
option(ENABLE_TSAN "Build with TSan" OFF)
option(ENABLE_COVERAGE "Build with coverage instrumentation" OFF)

if(PROJECT_IS_TOP_LEVEL)
    renderer_check_compiler()
    if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    endif()
endif()

# ---- Global settings ---------------------------------------------------------

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

if(PROJECT_IS_TOP_LEVEL)
    include(RendererOutputDirectories)
endif()

include(RendererProjectOptions)
include(RendererThirdParty)
include(RendererShaders)

# ---- Targets -----------------------------------------------------------------

file(GLOB_RECURSE RENDERER_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB_RECURSE RENDERER_HEADERS CONFIGURE_DEPENDS "include/renderer/*.hpp" "include/renderer/*.inl")

add_library(Renderer SHARED ${RENDERER_SOURCES} ${RENDERER_HEADERS})
add_library(Renderer::Renderer ALIAS Renderer)
target_compile_features(Renderer PUBLIC cxx_std_23)
target_include_directories(Renderer PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")

renderer_link_thirdparty(Renderer)
renderer_set_project_options(Renderer)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${RENDERER_SOURCES} ${RENDERER_HEADERS})

# ---- Tests -------------------------------------------------------------------

if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    enable_testing()
    add_subdirectory(tests)
endif()
