cmake_minimum_required(VERSION 3.9)
project(wfc_omp_benchmarks LANGUAGES CXX)

make_directory(results)

set(CMAKE_CXX_STANDARD 17)
set(DEFAULT_BUILD_TYPE "Release")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  message(STATUS "Setting build type to '${DEFAULT_BUILD_TYPE}' as none was specified.")
  set(CMAKE_BUILD_TYPE "${DEFAULT_BUILD_TYPE}" CACHE STRING "Choose the type of build." FORCE)
endif()

set(LIB_PATH ${CMAKE_SOURCE_DIR}/../lib)
set(INCLUDE_PATH ${CMAKE_SOURCE_DIR}/../src/include)

find_library( FASTWFC_LIB
  NAMES fastwfc_static
  HINTS ${LIB_PATH}
    )
find_package(OpenMP REQUIRED)

add_executable(${PROJECT_NAME} src/lib/main.cpp)
target_link_libraries(${PROJECT_NAME} ${FASTWFC_LIB} OpenMP::OpenMP_CXX)
target_include_directories(${PROJECT_NAME} PUBLIC ${INCLUDE_PATH})

target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/include>)
