cmake_minimum_required(VERSION 2.8)

project(SRHookVtable)

add_library(${PROJECT_NAME} INTERFACE)

add_custom_target(${PROJECT_NAME}_ide SOURCES SRHookVtable.hpp SRHookVtableExt.hpp)
