cmake_minimum_required(VERSION 3.10)
project(LockFreeCircusQueue)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compiler-specific options (VS 2015 support)
if(MSVC)
    add_compile_options(/W4 /WX)
    # VS 2015 specific flags
    if(MSVC_VERSION GREATER_EQUAL 1900)
        add_compile_options(/std:c++11)
    endif()
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Create the main library (header-only)
add_library(lockfree_circus_queue INTERFACE)
target_include_directories(lockfree_circus_queue INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

# Test executable
add_executable(test_circus_queue test_circus_queue.cpp)
target_link_libraries(test_circus_queue lockfree_circus_queue)

# Benchmark executable
add_executable(benchmarks benchmarks/benchmarks.cpp)
target_link_libraries(benchmarks lockfree_circus_queue)

# Enable testing
enable_testing()
add_test(NAME test_circus_queue COMMAND test_circus_queue)

# Install targets
install(TARGETS lockfree_circus_queue
    EXPORT LockFreeCircusQueueTargets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
    INCLUDES DESTINATION include
)

install(FILES lockfree_circus_queue.h
    DESTINATION include
)

install(EXPORT LockFreeCircusQueueTargets
    FILE LockFreeCircusQueueTargets.cmake
    NAMESPACE LockFreeCircusQueue::
    DESTINATION lib/cmake/LockFreeCircusQueue
)
