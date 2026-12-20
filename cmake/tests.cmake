# Functions that add the tests and benchmarks of a module. Both do nothing when
# EMBER_BUILD_TESTS is off, so modules can call them unconditionally.

# Adds the test executable of a module and registers it with CTest.
# Usage: ember_add_tests(<module> <test sources>...), for example ember_add_tests(core
# tests/time_test.cpp). The executable is named ember_<module>_tests and links ember::<module>.
function(ember_add_tests module)
    if(NOT EMBER_BUILD_TESTS)
        return()
    endif()
    set(target ember_${module}_tests)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE ember::${module} ember_catch2)
    ember_enable_warnings(${target})
    add_test(NAME ${target} COMMAND ${target})
endfunction()

# Adds the benchmark executable of a module. Benchmarks use Catch2 like the tests, but they
# are not registered with CTest, because they measure time instead of checking results.
# Usage: ember_add_benchmarks(<module> <benchmark sources>...). The executable is named
# ember_<module>_benchmarks and links ember::<module>.
function(ember_add_benchmarks module)
    if(NOT EMBER_BUILD_TESTS)
        return()
    endif()
    set(target ember_${module}_benchmarks)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE ember::${module} ember_catch2)
    ember_enable_warnings(${target})
endfunction()
