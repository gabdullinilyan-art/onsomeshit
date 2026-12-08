cmake_minimum_required(VERSION 2.8)

project(SRSignal)

add_library(${PROJECT_NAME} INTERFACE)

add_custom_target(${PROJECT_NAME}_ide SOURCES SRSignal.hpp)
