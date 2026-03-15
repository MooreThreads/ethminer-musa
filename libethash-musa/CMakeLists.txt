find_package(MUSAToolkit REQUIRED)

# Set MUSA compiler flags
set(CMAKE_MUSA_FLAGS "${CMAKE_MUSA_FLAGS} -O3")

file(GLOB sources "*.cpp" "*.mu")
file(GLOB headers "*.h" "*.muh")

add_library(ethash-musa STATIC ${sources} ${headers})
target_link_libraries(ethash-musa ethcore ethash::ethash Boost::thread MUSA::musart)
target_include_directories(ethash-musa PUBLIC ${MUSAToolkit_INCLUDE_DIRS})
target_include_directories(ethash-musa PRIVATE .. ${CMAKE_CURRENT_BINARY_DIR})

# Enable .mu file compilation with mcc
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/ethash_musa_miner_kernel.mu PROPERTIES LANGUAGE MUSA)
