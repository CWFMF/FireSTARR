# HACK: inherits from other file so don't need more than this?
cmake_minimum_required(VERSION 3.31.6)

set(DIR_SRC .)

set(LIB_NAME lib_test_common)
file(GLOB_RECURSE FILES_CPP ${DIR_SRC} *.cpp)
add_library(${LIB_NAME} OBJECT ${FILES_CPP})
target_link_libraries(${LIB_NAME} PUBLIC fs)
include_directories(../../)
