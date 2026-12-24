# Implemento virtual: el firmware como programa de PC. Ver README.md
#   cmake -S host -B build-host && cmake --build build-host --config Release
cmake_minimum_required(VERSION 3.16)
project(VirtualRpmCounter CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
# Un solo exe que arranca en un Windows limpio, sin instalar el runtime de Visual C++
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Como el firmware, usa la ultima version de AgIsoStack++. Los releases pasan aqui el commit exacto.
set(STACK_VERSION "main" CACHE STRING "Rama o commit de AgIsoStack++")

set(CAN_DRIVER "ProemionCANlink" CACHE STRING "" FORCE)
include(FetchContent)
FetchContent_Declare(
  AgIsoStack
  GIT_REPOSITORY https://github.com/Open-Agriculture/AgIsoStack-plus-plus.git
  GIT_TAG ${STACK_VERSION})
FetchContent_MakeAvailable(AgIsoStack)
find_package(Threads REQUIRED)

set(SRC "${CMAKE_CURRENT_SOURCE_DIR}/../src")
set(IOP "${SRC}/object_pool/object_pool.iop")
set(POOL "${CMAKE_CURRENT_BINARY_DIR}/object_pool_data.cpp")
add_custom_command(
  OUTPUT "${POOL}"
  COMMAND ${CMAKE_COMMAND} "-DIOP=${IOP}" "-DOUTPUT=${POOL}" -P "${CMAKE_CURRENT_SOURCE_DIR}/pool_to_cpp.cmake"
  DEPENDS "${IOP}" pool_to_cpp.cmake)

add_executable(VirtualRpmCounter
  main.cpp simulated_board.cpp "${POOL}"
  "${SRC}/vt_application.cpp" "${SRC}/rpm_counter.cpp" "${SRC}/sensor_simple.cpp" "${SRC}/outputs_manager.cpp")
target_include_directories(VirtualRpmCounter PRIVATE . shim ../include)
target_link_libraries(VirtualRpmCounter PRIVATE isobus::Isobus isobus::HardwareIntegration isobus::Utility Threads::Threads)
target_compile_definitions(VirtualRpmCounter PRIVATE STACK_VERSION="${STACK_VERSION}")
if(MSVC)
  target_compile_options(VirtualRpmCounter PRIVATE /utf-8)
endif()

enable_testing()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME virtual_implement
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/virtual_implement_test.py" $<TARGET_FILE:VirtualRpmCounter>)
set_tests_properties(virtual_implement PROPERTIES TIMEOUT 120)
