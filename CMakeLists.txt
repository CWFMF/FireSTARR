cmake_minimum_required(VERSION 3.31.6)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(DIR_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/cpp)
set(DIR_SRC_TEST_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/src/cpp/test)
set(DIR_SRC_TEST_COMMON ${CMAKE_CURRENT_SOURCE_DIR}/src/cpp/test/common)

if(NOT DEFINED CPU_TUNE_ONLY)
  set(CPU_TUNE_ONLY TRUE)
endif()
if(NOT DEFINED CPU_TARGET)
  set(CPU_TARGET "generic")
endif()

if(NOT VCPKG_ROOT)
  set(VCPKG_ROOT $ENV{VCPKG_ROOT})
endif()
if(NOT VCPKG_ROOT)
  set(VCPKG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg")
endif()
# if(NOT VCPKG_DEFAULT_TRIPLET)
#   set(VCPKG_DEFAULT_TRIPLET $ENV{VCPKG_DEFAULT_TRIPLET})
# endif()
message("VCPKG_TARGET_TRIPLET = ${VCPKG_TARGET_TRIPLET}")
if(NOT VCPKG_TARGET_TRIPLET)
  set(VCPKG_TARGET_TRIPLET $ENV{VCPKG_TARGET_TRIPLET})
endif()
message("VCPKG_TARGET_TRIPLET = ${VCPKG_TARGET_TRIPLET}")
# if(NOT VCPKG_TARGET_TRIPLET)
#   set(VCPKG_TARGET_TRIPLET ${VCPKG_DEFAULT_TRIPLET})
# endif()
message("VCPKG_DEFAULT_TRIPLET = ${VCPKG_DEFAULT_TRIPLET}")
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE dynamic)
set(VCPKG_BUILD_TYPE release)
set(ENV{VCPKG_ROOT} "${VCPKG_ROOT}")
set(ENV{VCPKG_DISABLE_METRICS} 1)
set(ENV{VCPKG_INSTALLED_DIR} "${VCPKG_ROOT}/installed")

if(NOT EXISTS "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
  find_package(Git REQUIRED)
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg-configuration.json" VCPKG_CONFIGURATION)
  string(JSON VCPKG_BASELINE ERROR_VARIABLE VCPKG_JSON_ERROR GET
    "${VCPKG_CONFIGURATION}" default-registry baseline
  )
  if(VCPKG_JSON_ERROR)
    message(FATAL_ERROR "Unable to read vcpkg baseline: ${VCPKG_JSON_ERROR}")
  endif()
  file(MAKE_DIRECTORY "${VCPKG_ROOT}")
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" clone --quiet https://github.com/microsoft/vcpkg.git "${VCPKG_ROOT}"
    RESULT_VARIABLE VCPKG_CLONE_RESULT
  )
  if(NOT VCPKG_CLONE_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to clone vcpkg into ${VCPKG_ROOT}")
  endif()
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" checkout --quiet "${VCPKG_BASELINE}"
    WORKING_DIRECTORY "${VCPKG_ROOT}"
    RESULT_VARIABLE VCPKG_CHECKOUT_RESULT
  )
  if(NOT VCPKG_CHECKOUT_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to checkout vcpkg baseline ${VCPKG_BASELINE}")
  endif()
  if(WIN32)
    set(VCPKG_BOOTSTRAP_COMMAND cmd /c "${VCPKG_ROOT}/bootstrap-vcpkg.bat" -disableMetrics)
  else()
    set(VCPKG_BOOTSTRAP_COMMAND "${VCPKG_ROOT}/bootstrap-vcpkg.sh" -disableMetrics)
  endif()
  execute_process(
    COMMAND ${VCPKG_BOOTSTRAP_COMMAND}
    WORKING_DIRECTORY "${VCPKG_ROOT}"
    RESULT_VARIABLE VCPKG_BOOTSTRAP_RESULT
  )
  if(NOT VCPKG_BOOTSTRAP_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to bootstrap vcpkg")
  endif()
endif()

set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
  CACHE STRING "Vcpkg toolchain file")

if(WIN32)
  set(CMAKE_FIND_LIBRARY_SUFFIXES ".lib")

#   # Enable Hot Reload for MSVC compilers if supported.
#   if(POLICY CMP0141)
#     cmake_policy(SET CMP0141 NEW)
#     string(CONCAT MSVC_OPTIONS "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>"
#            ",$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,"
#            "$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
#     set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
#         ${MSVC_OPTIONS})
#   endif()
endif()

message("CMAKE_CURRENT_SOURCE_DIR = ${CMAKE_CURRENT_SOURCE_DIR}")

project(firestarr)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
message("CMAKE_BUILD_TYPE = ${CMAKE_BUILD_TYPE}")

include(cmake/TuneArchCPU.cmake)
message("COMPILER_TUNING = ${COMPILER_TUNING}")
if (COMPILER_TUNING)
  add_compile_options(${COMPILER_TUNING})
endif()

if (WIN32)
  # HACK: use same settings for RelWitDebInfo since can't figure out how to work with vcpkg
  add_compile_options(
    "$<$<CONFIG:Release,RelWithDebInfo>:/O2>"
    "$<$<CONFIG:MinSizeRel>:/Os>"
    "$<$<CONFIG:Debug>:/Od>")
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  # HACK: avoid error for now
  # fatal error C1128: number of sections exceeded object file format limit: compile with /bigobj
  add_compile_options(
    "$<$<CONFIG:Debug>:/bigobj>")
  add_compile_options(/fp:strict)
else()
  if(CMAKE_VERBOSE_OPTIMIZATIONS)
    add_compile_options(-fopt-info-vec-all)
  endif()
  if (CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    add_compile_options(-fexcess-precision=standard -frounding-math)
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-ffp-model=strict)
  endif()
  add_compile_options(
    "$<$<CONFIG:Release,RelWithDebInfo>:-O3;>"
    "$<$<CONFIG:MinSizeRel>:-Os;>"
    "$<$<CONFIG:Debug>:-O0;>")
  # FIX: disable to avoid for now:
  #   clang++: warning: -ltcmalloc: 'linker' input unused [-Wunused-command-line-argument]
  # add_compile_options("$<$<CONFIG:Debug,RelWithDebInfo>:-ltcmalloc;>")
  add_compile_options(
    "$<$<CONFIG:Debug,RelWithDebInfo>:-g;-fno-omit-frame-pointer;>")
  include(cmake/ASAN.cmake)
endif()
message("CMAKE_CXX_FLAGS = ${CMAKE_CXX_FLAGS}")

include(cmake/Version.cmake)

# set compiler warnings
if(CMAKE_QUIET_MAKEFILE)
  message("Not turning warnings on")
else()
  include(cmake/CompilerWarnings.cmake)
  add_compile_options(${PROJECT_WARNINGS_CXX})
endif()

if (WIN32)
  add_compile_options(/permissive- /EHsc /fp:strict)
  add_link_options(/NODEFAULTLIB:MSVCRT)
# else()
#   list(APPEND CMAKE_MODULE_PATH "/usr/lib/x86_64-linux-gnu/cmake")
endif()

enable_testing()

add_subdirectory(${DIR_SRC}/fs)
# HACK: just get this working before worrying about listing directories
add_subdirectory(${DIR_SRC_TEST_ROOT}/common)
add_subdirectory(${DIR_SRC_TEST_ROOT}/fbp)
add_subdirectory(${DIR_SRC_TEST_ROOT}/fwi)

function(add_bin target_name)
  message("Adding binary for ${target_name}")
  # HACK: put actual tests in test folder but use same function for main binary
  set(is_test FALSE)
  if(target_name MATCHES "^test_")
    set(is_test TRUE)
    # use front of file name to determine files to include
    string(REGEX REPLACE "^test_([^_]*).*$" "\\1" bin_root "${target_name}")
    set(DIR_SRC_TEST ${DIR_SRC_TEST_ROOT}/${bin_root})
    # file(GLOB FILES_TEST_CPP ${DIR_SRC_TEST}/*.cpp)
    # # include test folder for common code
    # file(GLOB FILES_TEST_COMMON_CPP ${DIR_SRC_TEST_COMMON}/*.cpp)
    set(FILE_BIN_CPP ${DIR_SRC_TEST_ROOT}/${target_name}.cpp)
    set(FILES_TEST_CPP ${FILES_TEST_CPP} ${FILES_TEST_COMMON_CPP})
    message("FILES_TEST_CPP=${FILES_TEST_CPP}")
  else()
    set(FILE_BIN_CPP ${DIR_SRC}/${target_name}.cpp)
    set(FILES_TEST_CPP "")
  endif()
  # include file with main() for each target_name
  add_executable(${target_name} ${FILE_BIN_CPP} ${FILE_VERSION_CPP} ${FILES_TEST_CPP})
  if(is_test)
    target_link_libraries(${target_name} PUBLIC lib_test_common)
    if(EXISTS ${DIR_SRC_TEST})
      target_link_libraries(${target_name} PUBLIC lib_test_${bin_root})
    endif()
  endif()
  target_include_directories(${target_name} PUBLIC ${DIR_SRC} ${DIR_SRC_TEST})
  target_link_libraries(${target_name} PUBLIC fs)
  set(CMAKE_CXX_STANDARD_LIBRARIES "-latomic")
# FIX: wrap anything new that might be breaking windows workflow
if(LINUX)
  if(ASAN_ARGS)
    add_compile_options(${ASAN_ARGS})
  endif()
    target_link_options(${target_name} BEFORE PUBLIC ${ASAN_ARGS})
endif()
# FIX: wrap anything new that might be breaking windows workflow
  add_custom_command(
    TARGET ${target_name}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${target_name}> ../)
  # HACK: ensure built for testing
  add_test(build_${target_name}
      "${CMAKE_COMMAND}" --build ${CMAKE_BINARY_DIR} --target ${target_name})
  set_tests_properties(build_${target_name}
    PROPERTIES DEPENDS ${PROJECT_NAME})
  if (APPLE)
    target_link_options(${target_name} PUBLIC LINKER:-no_warn_duplicate_libraries)
  endif()
  if(NOT "${PROJECT_NAME}" STREQUAL "${target_name}")
    set_tests_properties(build_${target_name}
      PROPERTIES FIXTURES_SETUP ${target_name}_fixture)
    # HACK: run tests from root so settings.ini is correct
    set(bin_dir "$<TARGET_FILE_DIR:${target_name}>/..")
    set(bin_path "${bin_dir}/${target_name}")
    add_test(
      NAME ${target_name}
      WORKING_DIRECTORY "${bin_dir}"
      COMMAND "${bin_path}" -v)
    if(WIN32)
      set_property(
        TEST ${target_name}
        PROPERTY ENVIRONMENT_MODIFICATION PATH=path_list_append:$<TARGET_RUNTIME_DLL_DIRS:${target_name}>)
    endif()
    set_tests_properties(${target_name}
      PROPERTIES FIXTURES_REQUIRED ${target_name}_fixture)
  endif()
endfunction()

add_bin(${PROJECT_NAME})

# create test target for every file in directory
file(GLOB FILES_TEST_ROOT_CPP ${DIR_SRC_TEST_ROOT}/*.cpp)
foreach(target_name ${FILES_TEST_ROOT_CPP})
  string(REGEX REPLACE ".*\/([^/]+)\.cpp$" "\\1" target_name "${target_name}")
  add_bin(${target_name})
endforeach()

if(NOT ASAN_ARGS)
  file(GLOB_RECURSE FILES_FORMAT ${DIR_SRC} *.h *.cpp)
  include(cmake/TidyFormat.cmake)
endif()

set(PROJ_DB "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/proj/proj.db")
if(NOT EXISTS "${PROJ_DB}")
  message(FATAL_ERROR "PROJ database not found: ${PROJ_DB}")
endif()
message("proj.db path is ${PROJ_DB}")
add_custom_command(
  TARGET ${PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy "${PROJ_DB}" "${CMAKE_CURRENT_SOURCE_DIR}")

set(DIR_DIST "${CMAKE_BINARY_DIR}/dist/")

set(FILES_DIST
  "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
  "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
  "${CMAKE_CURRENT_SOURCE_DIR}/ORIGIN.md"
  "${FILE_VERSION}"
  "${CMAKE_CURRENT_SOURCE_DIR}/fuel.lut"
  "${PROJ_DB}"
  "${CMAKE_CURRENT_SOURCE_DIR}/settings.ini"
  "$<TARGET_FILE:${PROJECT_NAME}>"
)
make_directory("${DIR_DIST}")
add_custom_command(
  TARGET ${PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy -t "${DIR_DIST}" ${FILES_DIST})

set(DIR_LICENSE "${DIR_DIST}/copyright")
make_directory("${DIR_LICENSE}")

file(GLOB_RECURSE PKG_DIRS "${VCPKG_ROOT}/packages/**/copyright")
foreach(FILE_COPYRIGHT ${PKG_DIRS})
  get_filename_component(LICENSE_LIB_DIR ${FILE_COPYRIGHT} DIRECTORY)
  get_filename_component(LICENSE_LIB_NAME ${LICENSE_LIB_DIR} NAME)
  add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy "${FILE_COPYRIGHT}" "${DIR_LICENSE}/${LICENSE_LIB_NAME}")
endforeach()

if (WIN32)
  set(ARCHIVE_SUFFIX "zip")
  set(OUTPUT_ARCHIVE "${CMAKE_BINARY_DIR}/${PROJECT_NAME}.${ARCHIVE_SUFFIX}")

  add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    WORKING_DIRECTORY "${DIR_DIST}"
    COMMAND ${CMAKE_COMMAND} -E tar -cvf "${OUTPUT_ARCHIVE}" --format=zip .)
else()
  set(ARCHIVE_SUFFIX "tar.gz")
  set(OUTPUT_ARCHIVE "${CMAKE_BINARY_DIR}/${PROJECT_NAME}.${ARCHIVE_SUFFIX}")

  add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    WORKING_DIRECTORY "${DIR_DIST}"
    COMMAND ${CMAKE_COMMAND} -E tar -cvfz "${OUTPUT_ARCHIVE}" .)
endif()
