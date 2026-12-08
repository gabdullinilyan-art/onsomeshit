cmake_minimum_required(VERSION 2.8)

project(Serialization)

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} SRC)
add_library(${PROJECT_NAME} STATIC ${SRC})
set_target_properties(${PROJECT_NAME} PROPERTIES
	CXX_STANDARD 17
	CXX_STANDARD_REQUIRED YES
	CXX_EXTENSIONS NO
)
target_link_libraries(${PROJECT_NAME})
