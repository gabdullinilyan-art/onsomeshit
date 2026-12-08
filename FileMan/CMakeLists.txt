cmake_minimum_required(VERSION 2.8)

project(FileMan)

option(SERIALIZATION "Use serialization library [ON/OFF]" ON)
option(EXAMPLE "Build example [ON/OFF]" OFF)
set(CHARSET "CP1251" CACHE STRING "Charset for this library [cp1251,utf8,..]")
message(STATUS "Selected charset is ${CHARSET}")

ADD_DEFINITIONS(-DWIN32=1)

find_program(CCACHE_FOUND ccache)
if(CCACHE_FOUND)
	set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE ccache)
	set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK ccache)
endif(CCACHE_FOUND)

if(${EXAMPLE})
	set(SERIALIZATION ON)
endif(${EXAMPLE})

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_NAME}_LIST)
if(${SERIALIZATION})
	add_subdirectory(Serialization)
else(${SERIALIZATION})
	LISR(REMOVE_ITEM ${${PROJECT_NAME}_LIST} "ciniserialization.cpp")
endif(${SERIALIZATION})

add_definitions("-ffunction-sections -fexec-charset=${CHARSET} -pipe -w")
set(CMAKE_SHARED_LINKER_FLAGS "-Wl,--gc-sections -ffast-math")

add_library(${PROJECT_NAME} STATIC ${${PROJECT_NAME}_LIST})

if(${SERIALIZATION})
	target_link_libraries(${PROJECT_NAME} Serialization)
else(${SERIALIZATION})
	target_link_libraries(${PROJECT_NAME})
endif(${SERIALIZATION})

if(${EXAMPLE})
	add_subdirectory(example)
endif(${EXAMPLE})
