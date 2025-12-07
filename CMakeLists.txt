cmake_minimum_required(VERSION 3.10)
project(keradb-cpp VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find the keradb library
set(keradb_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../target/release")
set(keradb_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../include")

# Header files
set(HEADERS
    include/keradb.hpp
    ${keradb_INCLUDE_DIR}/keradb.h
)

# Create interface library for C++ wrapper
add_library(keradb-cpp INTERFACE)
target_include_directories(keradb-cpp INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${keradb_INCLUDE_DIR}>
    $<INSTALL_INTERFACE:include>
)

# Link to keradb library
target_link_libraries(keradb-cpp INTERFACE
    ${keradb_LIB_DIR}/${CMAKE_SHARED_LIBRARY_PREFIX}keradb${CMAKE_SHARED_LIBRARY_SUFFIX}
)

# Examples
option(BUILD_EXAMPLES "Build examples" ON)

if(BUILD_EXAMPLES)
    add_executable(basic_example examples/basic.cpp)
    target_link_libraries(basic_example keradb-cpp)
    
    add_executable(basic_c_example examples/basic_c.c)
    target_include_directories(basic_c_example PRIVATE ${keradb_INCLUDE_DIR})
    target_link_libraries(basic_c_example
        ${keradb_LIB_DIR}/${CMAKE_SHARED_LIBRARY_PREFIX}keradb${CMAKE_SHARED_LIBRARY_SUFFIX}
    )
endif()

# Benchmarks
option(BUILD_BENCHMARKS "Build benchmarks (requires SQLite3)" ON)

if(BUILD_BENCHMARKS)
    # Find SQLite3
    find_package(SQLite3 QUIET)
    
    if(SQLite3_FOUND)
        add_executable(benchmark examples/benchmark.cpp)
        target_include_directories(benchmark PRIVATE ${keradb_INCLUDE_DIR})
        target_link_libraries(benchmark 
            ${keradb_LIB_DIR}/${CMAKE_SHARED_LIBRARY_PREFIX}keradb${CMAKE_SHARED_LIBRARY_SUFFIX}
            SQLite::SQLite3
        )
        message(STATUS "SQLite3 found - benchmark will be built")
    else()
        # Try pkg-config
        find_package(PkgConfig QUIET)
        if(PKG_CONFIG_FOUND)
            pkg_check_modules(SQLITE3 sqlite3)
        endif()
        
        if(SQLITE3_FOUND)
            add_executable(benchmark examples/benchmark.cpp)
            target_include_directories(benchmark PRIVATE 
                ${keradb_INCLUDE_DIR}
                ${SQLITE3_INCLUDE_DIRS}
            )
            target_link_libraries(benchmark 
                ${keradb_LIB_DIR}/${CMAKE_SHARED_LIBRARY_PREFIX}keradb${CMAKE_SHARED_LIBRARY_SUFFIX}
                ${SQLITE3_LIBRARIES}
            )
            message(STATUS "SQLite3 found via pkg-config - benchmark will be built")
        else()
            message(WARNING "SQLite3 not found - benchmark will not be built. Install sqlite3 development package.")
        endif()
    endif()
endif()

# Install
install(FILES ${HEADERS} DESTINATION include/keradb)
