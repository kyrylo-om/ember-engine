cmake_minimum_required(VERSION 4.2)

# Enables `import std;`, which CMake still marks as experimental. The value is tied to the
# CMake version and has to be updated together with cmake_minimum_required.
set(ember_import_std_uuid "d0edc3af-4c50-42ea-a356-e2862fe7a444")

# These settings only work before the first project() call. When Ember is added to a game
# with add_subdirectory or FetchContent, the game's own CMakeLists.txt has to make them, and
# Ember takes the game's settings unchanged (they are checked below).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "${ember_import_std_uuid}")

    set(CMAKE_CXX_STANDARD 26)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    # Standard C++ only, without compiler extensions, so the code stays portable
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_CXX_MODULE_STD ON)
endif()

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

# All on when Ember is built on its own and off when a game includes it, so a game builds
# only the engine libraries, and a new compiler warning in Ember code does not break its build.
option(EMBER_WARNINGS_AS_ERRORS "Treat warnings in Ember code as errors" ${PROJECT_IS_TOP_LEVEL})
option(EMBER_BUILD_EXAMPLES "Build the example games" ${PROJECT_IS_TOP_LEVEL})
option(EMBER_BUILD_TESTS "Build the tests and benchmarks of Ember" ${PROJECT_IS_TOP_LEVEL})

# C++26 static reflection, used by the helpers in ember.common. The std module exports
# std::meta only when it is built with reflection, and CMake builds it with CMAKE_CXX_FLAGS
# but without the compile options of the targets. Every module must be built with the same
# setting, or GCC cannot merge the declarations that reach a file through several modules.
# So the flag is set before the third-party libraries, whose modules are imported as well.
if(PROJECT_IS_TOP_LEVEL)
    string(APPEND CMAKE_CXX_FLAGS " -freflection")
else()
    # A game has to make the same settings as the branch at the top of this file, and add
    # the flag itself, because the std module and its own modules are built with them too.
    # Mismatched settings would otherwise end in a GCC error about merging modules.
    set(missing_settings "")
    if(NOT CMAKE_EXPERIMENTAL_CXX_IMPORT_STD STREQUAL ember_import_std_uuid)
        string(APPEND missing_settings
            "\n    set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD \"${ember_import_std_uuid}\")")
    endif()
    if(NOT CMAKE_CXX_STANDARD STREQUAL "26")
        string(APPEND missing_settings "\n    set(CMAKE_CXX_STANDARD 26)")
    endif()
    if(NOT CMAKE_CXX_MODULE_STD)
        string(APPEND missing_settings "\n    set(CMAKE_CXX_MODULE_STD ON)")
    endif()
    if(missing_settings)
        set(missing_settings "\nbefore its project() call:${missing_settings}")
    endif()
    # Not before project(): CMake checks the compiler there without -std=c++26, and GCC
    # rejects -freflection without it, so CMake would not find the std module.
    if(NOT " ${CMAKE_CXX_FLAGS} " MATCHES " -freflection ")
        string(APPEND missing_settings "\nafter its project() call, before Ember is added:"
            "\n    string(APPEND CMAKE_CXX_FLAGS \" -freflection\")")
    endif()
    if(missing_settings)
        message(FATAL_ERROR "Ember needs these lines in the top-level CMakeLists.txt,"
            "${missing_settings}")
    endif()
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(compiler_warnings)
include(tests)
if(EMBER_BUILD_TESTS)
    enable_testing()
    include(catch2)
endif()
include(raylib)
include(imgui)
include(box2d)
include(stdexec)

# Build requirements of every Ember library, linked PUBLIC, so code that imports Ember
# modules is built with them as well: GCC needs the same flags for modules imported together.
add_library(ember_options INTERFACE)
# C++26 contracts check the preconditions of the engine API. They are checked only in Debug
# builds. A game gets the same rule for its own contracts: inline and template code of the
# Ember interfaces is compiled in the game's files, and its checks must not depend on which
# file compiled it.
target_compile_options(ember_options INTERFACE
    -fcontracts
    $<$<NOT:$<CONFIG:Debug>>:-fcontract-evaluation-semantic=ignore>
)
# GCC keeps the default handler of contract violations in this library
target_link_libraries(ember_options INTERFACE stdc++exp)

add_subdirectory(engine/common)
add_subdirectory(engine/ecs)
add_subdirectory(engine/core)
add_subdirectory(engine/services/platform)
add_subdirectory(engine/services/assets)
add_subdirectory(engine/services/debug)
add_subdirectory(engine/systems/animation)
add_subdirectory(engine/systems/physics)
add_subdirectory(engine/systems/particles)
add_subdirectory(engine/systems/render)

if(EMBER_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
