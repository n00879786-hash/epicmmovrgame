cmake_minimum_required(VERSION 3.20)
project(epicmmovrgame VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.6 COMPONENTS system network graphics window REQUIRED)

find_package(OpenXR QUIET)
if(OpenXR_FOUND)
  set(OPENXR_LINK OpenXR::openxr_loader)
else()
  set(OPENXR_LINK "")
endif()

add_library(epicmmomodule STATIC
  src/world.cpp
  src/openxr_probe.cpp
)
target_include_directories(epicmmomodule PUBLIC src)
target_link_libraries(epicmmomodule PUBLIC sfml-system sfml-network ${OPENXR_LINK})
target_compile_definitions(epicmmomodule PUBLIC
  $<$<BOOL:${OpenXR_FOUND}>:EPICMMO_OPENXR=1>
)

add_executable(epicmmovr_server src/server.cpp)
target_link_libraries(epicmmovr_server PRIVATE epicmmomodule sfml-network sfml-system)

add_executable(epicmmovr_client src/client.cpp)
target_link_libraries(epicmmovr_client PRIVATE epicmmomodule sfml-network sfml-system sfml-window sfml-graphics)

enable_testing()
add_executable(epicmmovr_tests src/tests.cpp)
target_link_libraries(epicmmovr_tests PRIVATE epicmmomodule sfml-system)
add_test(NAME epicmmovr_tests COMMAND epicmmovr_tests)

include(GNUInstallDirs)
install(TARGETS epicmmovr_server epicmmovr_client RUNTIME DESTINATION bin)
