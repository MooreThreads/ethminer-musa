find_package(MUSAToolkit REQUIRED)

# Find mcc compiler
find_program(MCC_EXECUTABLE mcc PATHS ${MUSAToolkit_BIN_DIR} /usr/local/musa/bin ENV PATH REQUIRED)

# Compile .mu kernel files with mcc using custom commands
set(MU_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/ethash_musa_miner_kernel.mu)
set(MU_OBJECTS "")

foreach(mu_file ${MU_SOURCES})
    get_filename_component(mu_name ${mu_file} NAME_WE)
    set(mu_obj ${CMAKE_CURRENT_BINARY_DIR}/${mu_name}.o)
    add_custom_command(
        OUTPUT ${mu_obj}
        COMMAND ${MCC_EXECUTABLE} -c -O3 -fPIC
            -I${CMAKE_CURRENT_SOURCE_DIR}/..
            -I${CMAKE_CURRENT_SOURCE_DIR}
            -I${MUSAToolkit_INCLUDE_DIRS}
            ${mu_file}
            -o ${mu_obj}
        DEPENDS ${mu_file}
            ${CMAKE_CURRENT_SOURCE_DIR}/keccak.muh
            ${CMAKE_CURRENT_SOURCE_DIR}/fnv.muh
            ${CMAKE_CURRENT_SOURCE_DIR}/dagger_shuffled.muh
            ${CMAKE_CURRENT_SOURCE_DIR}/musa_helper.h
            ${CMAKE_CURRENT_SOURCE_DIR}/ethash_musa_miner_kernel.h
            ${CMAKE_CURRENT_SOURCE_DIR}/ethash_musa_miner_kernel_globals.h
        COMMENT "Compiling MUSA kernel ${mu_name}.mu"
        VERBATIM
    )
    list(APPEND MU_OBJECTS ${mu_obj})
endforeach()

# C++ sources only (exclude .mu files from normal compilation)
file(GLOB cpp_sources "*.cpp")
file(GLOB headers "*.h" "*.muh")

add_library(ethash-musa STATIC ${cpp_sources} ${headers} ${MU_OBJECTS})
target_link_libraries(ethash-musa ethcore ethash::ethash Boost::thread MUSA::musart jsoncpp_static)
target_include_directories(ethash-musa PUBLIC ${MUSAToolkit_INCLUDE_DIRS})
target_include_directories(ethash-musa PRIVATE .. ${CMAKE_CURRENT_BINARY_DIR})
