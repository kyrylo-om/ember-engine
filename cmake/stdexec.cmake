# stdexec, the reference implementation of C++26 std::execution (senders and receivers),
# downloaded on the first configure. GCC 16 does not ship std::execution yet. Code links
# the target ember_stdexec and includes <stdexec/execution.hpp> in the global module fragment
# of its sources, so stdexec types never appear in exported declarations.
#
# A commit is pinned instead of a release: the release nvhpc-26.05 crashes GCC 16 with an
# internal compiler error. stdexec is header-only, and its own CMake project downloads
# further tools, so only the sources are fetched: SOURCE_SUBDIR points to a folder without
# a CMakeLists.txt.
include(FetchContent)

FetchContent_Declare(stdexec
    URL https://github.com/NVIDIA/stdexec/archive/21e4043b759b4ad8e57d88e4323de472b7b933c8.tar.gz
    URL_HASH SHA256=f5c7894aa6d4ab7c2fdcceadffd7eb83753ecf5ec34d0832a2ef622a9f88ec90
    SOURCE_SUBDIR headers-only
)
FetchContent_MakeAvailable(stdexec)

add_library(ember_stdexec INTERFACE)
# SYSTEM keeps warnings from its headers out of Ember code.
target_include_directories(ember_stdexec SYSTEM INTERFACE "${stdexec_SOURCE_DIR}/include")
