# Third-party dependencies, pinned by version and hash.
include(FetchContent)

# --- SQLite, with encryption (SQLite3 Multiple Ciphers) ----------------------
# Opens and writes plain databases as SQLite itself does; encrypts those given a key.
FetchContent_Declare(sqlite3mc
    URL      https://github.com/utelle/SQLite3MultipleCiphers/releases/download/v2.8.0/sqlite3mc-2.8.0-sqlite-3.54.1-amalgamation.zip
    URL_HASH SHA256=426d5f6c1800f6da21bb2f6b8c1ec8f7cd219b48bc4d54319859e5c345444c0f
)
FetchContent_MakeAvailable(sqlite3mc)
add_library(sqlite3mc STATIC "${sqlite3mc_SOURCE_DIR}/sqlite3mc_amalgamation.c")
add_library(SQLite::SQLite3 ALIAS sqlite3mc)
target_include_directories(sqlite3mc SYSTEM PUBLIC "${sqlite3mc_SOURCE_DIR}")
target_compile_definitions(sqlite3mc PUBLIC SQLITE_ENABLE_COLUMN_METADATA) # for SQLiteCpp
find_package(Threads REQUIRED)
target_link_libraries(sqlite3mc PRIVATE Threads::Threads ${CMAKE_DL_LIBS} $<$<PLATFORM_ID:Linux>:m>)

# --- Monocypher: locks the encryption key with a password --------------------
FetchContent_Declare(monocypher
    URL      https://github.com/LoupVaillant/Monocypher/releases/download/4.0.3/monocypher-4.0.3.tar.gz
             https://monocypher.org/download/monocypher-4.0.3.tar.gz
    URL_HASH SHA256=8cc9bc341a66249016db9bd70e9142d8d0aef9945973744b1ac05dbc55d8ee66
)
FetchContent_MakeAvailable(monocypher)
add_library(monocypher STATIC "${monocypher_SOURCE_DIR}/src/monocypher.c")
target_include_directories(monocypher SYSTEM PUBLIC "${monocypher_SOURCE_DIR}/src")

# Third-party code: its warnings are not ours to fix. Slow on purpose (the password), so
# optimized in debug builds too.
foreach(target sqlite3mc monocypher)
    if(MSVC)
        target_compile_options(${target} PRIVATE /w)
    else()
        target_compile_options(${target} PRIVATE -w $<$<CONFIG:Debug>:-O2>)
    endif()
endforeach()

# --- SQLiteCpp, over that SQLite ---------------------------------------------
set(SQLITECPP_INTERNAL_SQLITE OFF CACHE BOOL "" FORCE)
set(SQLITECPP_FIND_SQLITE     OFF CACHE BOOL "" FORCE)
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
