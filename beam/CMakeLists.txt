# Minimum required version of CMake
cmake_minimum_required(VERSION 3.10)

# Project name and language
project(beam C)

# Specify the executable and the source files
add_executable(beam main.c binary_parsing_helpers.c load.c)
target_link_libraries(beam z)

# A2.1 — the process PCB demo (heap/stack/mailbox)
add_executable(process_demo process.c)

