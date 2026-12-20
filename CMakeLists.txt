cmake_minimum_required(VERSION 4.2)

# Enables `import std;`, which CMake still marks as experimental. The value is tied to the
# CMake version and has to be updated together with cmake_minimum_required.
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "d0edc3af-4c50-42ea-a356-e2862fe7a444")

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Standard C++ only, without compiler extensions, so the code stays portable
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD ON)

project(ember
    VERSION 0.1.0
    DESCRIPTION "Minimalistic 2D game framework for modern C++"
    LANGUAGES CXX
)

if(NOT CMAKE_GENERATOR MATCHES "Ninja|Visual Studio")
    message(FATAL_ERROR "C++ modules need the Ninja or Visual Studio generator, "
        "not ${CMAKE_GENERATOR}. Configure with -G Ninja.")
endif()

# Used by clangd and other tools for code navigation
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(EMBER_WARNINGS_AS_ERRORS "Treat warnings in Ember code as errors" ON)

# C++26 static reflection, used by the helpers in ember.common. The std module exports
# std::meta only when it is built with reflection, and CMake builds it with CMAKE_CXX_FLAGS
# but without the compile options of the targets. Every module must be built with the same
# setting, or GCC cannot merge the declarations that reach a file through several modules.
# So the flag is set before the third-party libraries, whose modules are imported as well.
string(APPEND CMAKE_CXX_FLAGS " -freflection")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(compiler_warnings)
include(catch2)
include(raylib)
include(imgui)
include(box2d)
include(stdexec)

# C++26 contracts check the preconditions of the engine API. They are checked only in Debug
# builds. Set after the third-party targets, so it applies to Ember code only.
add_compile_options(-fcontracts $<$<NOT:$<CONFIG:Debug>>:-fcontract-evaluation-semantic=ignore>)
# GCC keeps the default handler of contract violations in this library
link_libraries(stdc++exp)

enable_testing()

add_subdirectory(engine/common)
add_subdirectory(engine/ecs)
add_subdirectory(engine/core)
add_subdirectory(engine/services/platform)
add_subdirectory(engine/services/assets)
add_subdirectory(engine/services/debug)
add_subdirectory(engine/systems/physics)
add_subdirectory(engine/systems/particles)
add_subdirectory(engine/systems/render)

add_subdirectory(examples)
