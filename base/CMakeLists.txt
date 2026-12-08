cmake_minimum_required(VERSION 2.8)

project(AsiBase)

ADD_DEFINITIONS(-DWIN32=1)

find_program(CCACHE_FOUND ccache)
if(CCACHE_FOUND)
	set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE ccache)
	set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK ccache)
endif(CCACHE_FOUND)


aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_NAME}_LIST)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/d3d9 ${PROJECT_NAME}_LIST)
	aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/d3d9/imgui ${PROJECT_NAME}_LIST)
		list(APPEND ${PROJECT_NAME}_LIST "${CMAKE_CURRENT_SOURCE_DIR}/d3d9/imgui/examples/imgui_impl_win32.cpp")
		list(APPEND ${PROJECT_NAME}_LIST "${CMAKE_CURRENT_SOURCE_DIR}/d3d9/imgui/examples/imgui_impl_dx9.cpp")
	aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/d3d9/ImWrapper ${PROJECT_NAME}_LIST)
		aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/d3d9/ImWrapper/components ${PROJECT_NAME}_LIST)
		aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/d3d9/ImWrapper/items ${PROJECT_NAME}_LIST)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/sys ${PROJECT_NAME}_LIST)

if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
	add_definitions("-ffunction-sections -pipe -w")
	set(CMAKE_SHARED_LINKER_FLAGS "-Wl,--gc-sections -ffast-math -fno-stack-protector")
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	add_definitions("-ffunction-sections -pipe -w")
	set(CMAKE_SHARED_LINKER_FLAGS "-Wl,--gc-sections -ffast-math")
endif()

add_library(${PROJECT_NAME} STATIC ${${PROJECT_NAME}_LIST})

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

if ("$ENV{DXSDK_DIR}" STREQUAL "")
	target_link_libraries(${PROJECT_NAME} d3d9 d3dx9 dxerr9 ${Boost_LIBRARIES})
else()
	target_link_libraries(${PROJECT_NAME} d3d9 d3dx9 DxErr ${Boost_LIBRARIES})
endif()
