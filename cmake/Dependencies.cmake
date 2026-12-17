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
