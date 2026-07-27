cmake_minimum_required(VERSION 3.28)
project(OS_Scheduler_Project C)

set(CMAKE_C_STANDARD 11)

# Compile main.c and scheduler.c into the final executable
add_executable(OS_Scheduler_Project main.c
        scheduler.h
        scheduler.c)