add_library(ember_core STATIC)
add_library(ember::core ALIAS ember_core)

target_sources(ember_core
    PUBLIC
        FILE_SET CXX_MODULES FILES
            core.cppm
            application.cppm
            event_bus.cppm
            log.cppm
            scheduler.cppm
            thread_pool.cppm
            time.cppm
    PRIVATE
        src/application.cpp
        src/event_bus.cpp
        src/log.cpp
        src/scheduler.cpp
        src/thread_pool.cpp
        src/time.cpp
)

target_link_libraries(ember_core
    PUBLIC
        ember_options
        ember::ecs
    PRIVATE
        ember_stdexec
)

ember_enable_warnings(ember_core)

ember_add_tests(core
    tests/application_test.cpp
    tests/event_bus_test.cpp
    tests/log_test.cpp
    tests/scheduler_test.cpp
    tests/thread_pool_test.cpp
    tests/time_test.cpp
)

ember_add_benchmarks(core
    benchmarks/core_benchmark.cpp
)
