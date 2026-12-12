cmake_minimum_required(VERSION 3.12)

get_filename_component(ROOT_PROJECT_NAME "${CMAKE_SOURCE_DIR}" NAME)
project("${ROOT_PROJECT_NAME}" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(patch_missing_std_headers root_dir)
	if(NOT EXISTS "${root_dir}")
		return()
	endif()
	file(GLOB_RECURSE _SRC_FILES CONFIGURE_DEPENDS
		"${root_dir}/*.h"
		"${root_dir}/*.hpp"
		"${root_dir}/*.cpp"
	)
	foreach(_F IN LISTS _SRC_FILES)
		string(REPLACE "\\" "/" _F_NORM "${_F}")
		string(FIND "${_F_NORM}" "/imgui/" _IS_IMGUI)
		if(NOT _IS_IMGUI EQUAL -1)
			continue()
		endif()

		file(READ "${_F}" _SRC)
		set(_PREFIX "")

		string(FIND "${_SRC}" "uint8_t" _U8)
		string(FIND "${_SRC}" "uint16_t" _U16)
		string(FIND "${_SRC}" "uint32_t" _U32)
		string(FIND "${_SRC}" "uint64_t" _U64)
		string(FIND "${_SRC}" "int16_t" _I16)
		string(FIND "${_SRC}" "int32_t" _I32)
		if(NOT _U8 EQUAL -1 OR NOT _U16 EQUAL -1 OR NOT _U32 EQUAL -1 OR NOT _U64 EQUAL -1 OR NOT _I16 EQUAL -1 OR NOT _I32 EQUAL -1)
			string(FIND "${_SRC}" "#include <cstdint>" _HAS_CSTDINT)
			if(_HAS_CSTDINT EQUAL -1)
				set(_PREFIX "${_PREFIX}#include <cstdint>\n")
			endif()
		endif()

		string(FIND "${_SRC}" "std::string" _S_STR)
		if(NOT _S_STR EQUAL -1)
			string(FIND "${_SRC}" "#include <string>" _HAS_STR)
			if(_HAS_STR EQUAL -1)
				set(_PREFIX "${_PREFIX}#include <string>\n")
			endif()
		endif()

		string(FIND "${_SRC}" "std::string_view" _S_SV)
		if(NOT _S_SV EQUAL -1)
			string(FIND "${_SRC}" "#include <string_view>" _HAS_SV)
			if(_HAS_SV EQUAL -1)
				set(_PREFIX "${_PREFIX}#include <string_view>\n")
			endif()
		endif()

		string(FIND "${_SRC}" "std::make_unique" _S_MU)
		string(FIND "${_SRC}" "std::unique_ptr" _S_UP)
		string(FIND "${_SRC}" "std::shared_ptr" _S_SP)
		if(NOT _S_MU EQUAL -1 OR NOT _S_UP EQUAL -1 OR NOT _S_SP EQUAL -1)
			string(FIND "${_SRC}" "#include <memory>" _HAS_MEM)
			if(_HAS_MEM EQUAL -1)
				set(_PREFIX "${_PREFIX}#include <memory>\n")
			endif()
		endif()

		string(FIND "${_SRC}" "std::runtime_error" _S_RE)
		if(NOT _S_RE EQUAL -1)
			string(FIND "${_SRC}" "#include <stdexcept>" _HAS_SE)
			if(_HAS_SE EQUAL -1)
				set(_PREFIX "${_PREFIX}#include <stdexcept>\n")
			endif()
		endif()

		string(FIND "${_SRC}" "std::deque" _S_DQ)
		if(NOT _S_DQ EQUAL -1)
			string(FIND "${_SRC}" "#include <deque>" _HAS_DQ)
			if(_HAS_DQ EQUAL -1)
				set(_PREFIX "${_PREFIX}#include <deque>\n")
			endif()
		endif()

		string(FIND "${_SRC}" "std::pair" _S_PR)
		if(NOT _S_PR EQUAL -1)
			string(FIND "${_SRC}" "#include <utility>" _HAS_UT)
			if(_HAS_UT EQUAL -1)
				set(_PREFIX "${_PREFIX}#include <utility>\n")
			endif()
		endif()

		if(NOT "${_PREFIX}" STREQUAL "")
			file(WRITE "${_F}" "${_PREFIX}${_SRC}")
		endif()
	endforeach()
endfunction()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/base")
	execute_process(COMMAND git clone https://gitlab.com/prime-hack/samp/plugins/templates/AsiBase --branch thin base WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/gtasa")
	execute_process(COMMAND git clone https://gitlab.com/prime-hack/samp/plugins/templates/gtasa gtasa WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/SRHookVtable")
	execute_process(COMMAND git clone https://gitlab.com/SR_team/SRHookVtable SRHookVtable WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/SRSignal")
	execute_process(COMMAND git clone https://gitlab.com/SR_team/SRSignal SRSignal WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/llmo")
	execute_process(COMMAND git clone https://gitlab.com/SR_team/llmo llmo WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/FileMan")
	execute_process(COMMAND git clone --recursive https://gitlab.com/SR_team/FileMan FileMan WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()

patch_missing_std_headers("${CMAKE_SOURCE_DIR}/base")
patch_missing_std_headers("${CMAKE_SOURCE_DIR}/gtasa")
patch_missing_std_headers("${CMAKE_SOURCE_DIR}/SRHookVtable")
patch_missing_std_headers("${CMAKE_SOURCE_DIR}/SRSignal")
patch_missing_std_headers("${CMAKE_SOURCE_DIR}/llmo")
patch_missing_std_headers("${CMAKE_SOURCE_DIR}/FileMan")
patch_missing_std_headers("${CMAKE_SOURCE_DIR}/ui")
patch_missing_std_headers("${CMAKE_SOURCE_DIR}/SilentAim")

if(NOT "$ENV{DXSDK_DIR}" STREQUAL "")
	include_directories("$ENV{DXSDK_DIR}/Include")
	link_directories("$ENV{DXSDK_DIR}/Lib/x86")
	add_definitions(-DDXSDK_FOR_VS=1)
endif()

set(_COMMON_INCLUDES
	"${CMAKE_SOURCE_DIR}"
	"${CMAKE_SOURCE_DIR}/base"
	"${CMAKE_SOURCE_DIR}/base/d3d9"
	"${CMAKE_SOURCE_DIR}/base/d3d9/imgui"
	"${CMAKE_SOURCE_DIR}/base/sys"
	"${CMAKE_SOURCE_DIR}/gtasa"
	"${CMAKE_SOURCE_DIR}/SRHookVtable"
	"${CMAKE_SOURCE_DIR}/SRSignal"
	"${CMAKE_SOURCE_DIR}/llmo"
	"${CMAKE_SOURCE_DIR}/FileMan"
	"${CMAKE_SOURCE_DIR}/ui"
	"${CMAKE_SOURCE_DIR}/SilentAim"
)
if(EXISTS "${CMAKE_SOURCE_DIR}/SilentAim/loader")
	list(APPEND _COMMON_INCLUDES "${CMAKE_SOURCE_DIR}/SilentAim/loader")
endif()
include_directories(${_COMMON_INCLUDES})

foreach(_DEP IN ITEMS base gtasa SRSignal llmo FileMan)
	if(EXISTS "${CMAKE_SOURCE_DIR}/${_DEP}/CMakeLists.txt")
		add_subdirectory("${CMAKE_SOURCE_DIR}/${_DEP}")
	endif()
endforeach()

file(GLOB_RECURSE UI_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/ui/*.cpp"
	"${CMAKE_SOURCE_DIR}/ui/*.h"
	"${CMAKE_SOURCE_DIR}/ui/*.hpp"
)
if(UI_SOURCES)
	add_library(ui_lib STATIC ${UI_SOURCES})
	target_include_directories(ui_lib PUBLIC ${_COMMON_INCLUDES})
	if(MINGW)
		target_compile_options(ui_lib PRIVATE -ffunction-sections -fexec-charset=CP1251 -pipe -w)
	elseif(MSVC)
		target_compile_options(ui_lib PRIVATE /EHsc)
	endif()
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/SilentAim")
	file(GLOB_RECURSE SILENTAIM_SOURCES CONFIGURE_DEPENDS
		"${CMAKE_SOURCE_DIR}/SilentAim/*.cpp"
		"${CMAKE_SOURCE_DIR}/SilentAim/*.h"
		"${CMAKE_SOURCE_DIR}/SilentAim/*.hpp"
	)
	if(SILENTAIM_SOURCES)
		add_library(SilentAim SHARED ${SILENTAIM_SOURCES})
		set_target_properties(SilentAim PROPERTIES
			PREFIX ""
			SUFFIX ".asi"
			CXX_STANDARD 17
			CXX_STANDARD_REQUIRED YES
			CXX_EXTENSIONS NO
		)
		if(MINGW)
			target_compile_options(SilentAim PRIVATE -ffunction-sections -fexec-charset=CP1251 -pipe -w)
			target_link_options(SilentAim PRIVATE -Wl,--gc-sections -ffast-math)
		endif()

		set(_SA_LIBS "")
		foreach(_T IN ITEMS AsiBase llmo gtasa FileMan)
			if(TARGET ${_T})
				list(APPEND _SA_LIBS ${_T})
			endif()
		endforeach()
		if(_SA_LIBS)
			target_link_libraries(SilentAim PRIVATE ${_SA_LIBS})
		endif()
		if(TARGET ui_lib)
			if(MINGW)
				target_link_libraries(SilentAim PRIVATE -Wl,--whole-archive ui_lib -Wl,--no-whole-archive)
			else()
				target_link_libraries(SilentAim PRIVATE ui_lib)
			endif()
		endif()
		if(MINGW)
			target_link_libraries(SilentAim PRIVATE crypto wininet iphlpapi ws2_32 crypt32)
		endif()
	endif()
endif()
