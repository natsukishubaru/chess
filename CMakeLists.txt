cmake_minimum_required(VERSION 3.16)
project(ChessGame VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")

# Output dirs
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Collect sources
file(GLOB_RECURSE SOURCES src/*.cpp)
add_executable(chess ${SOURCES})
target_include_directories(chess PRIVATE include)

# SFML version detection:
#   vcpkg on Windows ships SFML 3.x (namespaced targets: SFML::Graphics etc.)
#   apt on Linux/Homebrew on macOS ships SFML 2.x (sfml-graphics etc.)
# Try 3 first with no minimum version so vcpkg's 3.0.x is accepted,
# then fall back to requiring 2.5.
find_package(SFML 3 QUIET COMPONENTS Graphics Window System Audio)
if(SFML_FOUND)
    message(STATUS "Found SFML ${SFML_VERSION} (3.x)")
    target_link_libraries(chess PRIVATE SFML::Graphics SFML::Window SFML::System SFML::Audio)
else()
    find_package(SFML 2.5 COMPONENTS graphics window system audio REQUIRED)
    message(STATUS "Found SFML ${SFML_VERSION} (2.x)")
    target_link_libraries(chess PRIVATE sfml-graphics sfml-window sfml-system sfml-audio)
endif()

# Copy assets to build directory
add_custom_command(TARGET chess POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/assets
    $<TARGET_FILE_DIR:chess>/assets
    COMMENT "Copying assets to build directory"
)

# Install target
install(TARGETS chess DESTINATION bin)
install(DIRECTORY assets DESTINATION bin)

# Compiler warnings
if(MSVC)
    target_compile_options(chess PRIVATE /W4 /WX-)
else()
    target_compile_options(chess PRIVATE
        -Wall -Wextra -Wpedantic
        -Wno-unused-parameter
    )
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
