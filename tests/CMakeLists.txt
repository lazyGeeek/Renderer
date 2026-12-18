include(FetchContent)
include(GoogleTest)

set(INSTALL_GTEST OFF)
set(gtest_force_shared_crt ON)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
    SYSTEM
    FIND_PACKAGE_ARGS NAMES GTest)
FetchContent_MakeAvailable(googletest)

file(GLOB_RECURSE RENDERER_TEST_SOURCES CONFIGURE_DEPENDS "*.cpp")

add_executable(renderer_tests ${RENDERER_TEST_SOURCES})
target_link_libraries(renderer_tests PRIVATE Renderer GTest::gtest_main)
target_include_directories(renderer_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
set(RENDERER_TEST_SHADER_DIR "${CMAKE_CURRENT_BINARY_DIR}/Shaders")
renderer_add_shaders(renderer_tests DESTINATION "${RENDERER_TEST_SHADER_DIR}")
target_compile_definitions(renderer_tests PRIVATE
    RENDERER_TEST_SHADER_DIR="${RENDERER_TEST_SHADER_DIR}")
renderer_set_project_options(renderer_tests)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${RENDERER_TEST_SOURCES})

set(RENDERER_TEST_ENVIRONMENT "")
if(ENABLE_ASAN)
    list(APPEND RENDERER_TEST_ENVIRONMENT
        "LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/sanitizers/lsan.supp:print_suppressions=0")
endif()

gtest_discover_tests(renderer_tests
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:renderer_tests>"
    PROPERTIES ENVIRONMENT "${RENDERER_TEST_ENVIRONMENT}" TIMEOUT 120
    DISCOVERY_TIMEOUT 60)
