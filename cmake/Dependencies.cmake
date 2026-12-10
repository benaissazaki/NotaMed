# Third-party dependencies, pinned by version and hash.
include(FetchContent)

# --- SQLiteCpp (bundles the SQLite amalgamation) -----------------------------
set(SQLITECPP_INTERNAL_SQLITE ON  CACHE BOOL "" FORCE)
set(SQLITECPP_RUN_CPPLINT     OFF CACHE BOOL "" FORCE)
set(SQLITECPP_RUN_CPPCHECK    OFF CACHE BOOL "" FORCE)
set(SQLITECPP_BUILD_TESTS     OFF CACHE BOOL "" FORCE)
set(SQLITECPP_BUILD_EXAMPLES  OFF CACHE BOOL "" FORCE)
set(SQLITECPP_INSTALL         OFF CACHE BOOL "" FORCE)
set(SQLITECPP_INCLUDE_SCRIPT  OFF CACHE BOOL "" FORCE)

FetchContent_Declare(SQLiteCpp
    URL      https://github.com/SRombauts/SQLiteCpp/archive/refs/tags/3.4.0.tar.gz
    URL_HASH SHA256=9910ad8bc0a821856bd6d9fa7cb0b457883108f2b803700256b451077ed6dc05
    SYSTEM
)
FetchContent_MakeAvailable(SQLiteCpp)

# --- Monocypher (Ed25519 for licence keys; BSD-2-Clause or CC0) ---------------
FetchContent_Declare(monocypher
    URL      https://monocypher.org/download/monocypher-4.0.2.tar.gz
    URL_HASH SHA256=38d07179738c0c90677dba3ceb7a7b8496bcfea758ba1a53e803fed30ae0879c
    # Monocypher has no CMake build: only download it, the library is defined below.
    SOURCE_SUBDIR no-cmake
)
FetchContent_MakeAvailable(monocypher)
enable_language(C)
add_library(monocypher STATIC
    "${monocypher_SOURCE_DIR}/src/monocypher.c"
    "${monocypher_SOURCE_DIR}/src/optional/monocypher-ed25519.c"
)
target_include_directories(monocypher SYSTEM PUBLIC
    "${monocypher_SOURCE_DIR}/src"
    "${monocypher_SOURCE_DIR}/src/optional"
)
set_target_properties(monocypher PROPERTIES POSITION_INDEPENDENT_CODE ON)
