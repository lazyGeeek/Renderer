# Usage: cmake -DDIRECTORY=<dir> -P RendererRemoveCoverageData.cmake

file(GLOB_RECURSE files "${DIRECTORY}/*.gcda")
if(files)
    file(REMOVE ${files})
endif()
