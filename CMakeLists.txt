cmake_minimum_required(VERSION 3.20)
project(flashcsv LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_library(flashcsv INTERFACE)
target_include_directories(flashcsv INTERFACE include)
target_compile_features(flashcsv INTERFACE cxx_std_20)

function(add_flashcsv_test target_name source_file) 
    add_executable(${target_name} ${source_file})
    target_link_libraries(${target_name} PRIVATE flashcsv )
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic -fsanitize=address,undefined)
    target_link_options(${target_name} PRIVATE -fsanitize=address,undefined)

endfunction()

add_flashcsv_test(test_smoke tests/test_smoke.cpp)
add_flashcsv_test(test_result tests/test_result.cpp)
add_flashcsv_test(test_mapped_file tests/test_mapped_file.cpp)
add_flashcsv_test(test_parser tests/test_parser.cpp)