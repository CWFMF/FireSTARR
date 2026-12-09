# HACK: inherits from other file so don't need more than this?
cmake_minimum_required(VERSION 3.31.6)

set(DIR_SRC .)

set(target_name lib_test_common)
file(GLOB_RECURSE FILES_CPP ${DIR_SRC} *.cpp)
add_library(${target_name} OBJECT ${FILES_CPP})
target_link_libraries(${target_name} PUBLIC fs)
find_package(TBB CONFIG REQUIRED)
target_link_libraries(${target_name} PRIVATE TBB::tbb TBB::tbbmalloc)
include_directories(../../)
