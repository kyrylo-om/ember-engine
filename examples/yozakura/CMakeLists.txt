add_executable(yozakura main.cpp)

target_sources(yozakura
    PRIVATE
        FILE_SET CXX_MODULES FILES
            art.cppm
            sound.cppm
)

target_link_libraries(yozakura PRIVATE
    ember::core
    ember::debug
    ember::particles
    ember::physics
    ember::platform
    ember::render
)

# The debug overlay is added only to the debug build.
target_compile_definitions(yozakura PRIVATE EMBER_DEBUG=$<CONFIG:Debug>)

ember_enable_warnings(yozakura)
