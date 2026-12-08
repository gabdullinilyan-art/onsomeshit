cmake_minimum_required(VERSION 2.8)

project(SilentAim)
set(CMAKE_SHARED_LIBRARY_PREFIX "../")
set(CMAKE_SHARED_LIBRARY_SUFFIX ".asi")

option(MAP "Generate .map file [ON/OFF]" OFF)
option(UPX "Execute UPX after build [ON/OFF]" OFF)
option(ALLOWRENAME "Allow rename file of the project [ON/OFF]" ON)
option(EXPORT_LIST "Use list of export symbols [ON/OFF]" ON)

if(ALLOWRENAME)
	ADD_DEFINITIONS(-D_ALLOWRENAME=1)
endif(ALLOWRENAME)

ADD_DEFINITIONS(-DWIN32=1)

find_program(CCACHE_FOUND ccache)
if(CCACHE_FOUND)
	set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE ccache)
	set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK ccache)
endif(CCACHE_FOUND)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../base/d3d9/imgui)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../base/sys/SRSignal)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../base/llmo/SRHookVtable)


aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_NAME}_LIST)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/loader ${PROJECT_NAME}_LIST)


add_definitions("-ffunction-sections -fexec-charset=CP1251 -pipe -w")
set(CMAKE_SHARED_LINKER_FLAGS "-Wl,--strip-all -Wl,--gc-sections -ffast-math")
if (EXPORT_LIST)
	set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,--version-script='${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}.export'")
endif(EXPORT_LIST)
if(MAP)
	set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-Map=${PROJECT_NAME}.map")
endif(MAP)

add_library(${PROJECT_NAME} SHARED ${${PROJECT_NAME}_LIST})

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

add_custom_target(
  ${PROJECT_NAME}_bt
  COMMAND echo "\"#ifndef\" \"TIMESTAMP\"" > "build_time.h"
  COMMAND echo -n "\"#define\" \"TIMESTAMP\" " >> "build_time.h"
  COMMAND date "+%s" >> "build_time.h"
  COMMAND echo "\"#endif\"" >> "build_time.h"
  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)

add_dependencies(${PROJECT_NAME} ${PROJECT_NAME}_bt)

target_link_libraries(${PROJECT_NAME} AsiBase llmo gtasa FileMan)

if (UPX)
	add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND upx -9 $<TARGET_FILE:${PROJECT_NAME}>)
endif(UPX)
