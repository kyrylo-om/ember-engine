# Catch2 from third_party/catch2, compiled once and shared by all test executables.
# The amalgamated source already contains main(), so tests only define test cases.
add_library(ember_catch2 STATIC "${PROJECT_SOURCE_DIR}/third_party/catch2/catch_amalgamated.cpp")
target_include_directories(ember_catch2 SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/third_party/catch2")
# Plain headers only, so scanning for module imports is not needed
set_target_properties(ember_catch2 PROPERTIES CXX_SCAN_FOR_MODULES OFF)
