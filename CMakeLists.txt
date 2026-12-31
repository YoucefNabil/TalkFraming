cmake_minimum_required(VERSION 3.24)
project(TalkFraming VERSION 1.0.2 LANGUAGES CXX)

# Universal SE (1.5.97) + AE (1.6.x) SKSE plugin via CommonLibSSE-NG + Address Library.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)

set(COMMONLIB_SSE_PATH "" CACHE PATH "Path to CommonLibSSE-NG source directory")
if(NOT COMMONLIB_SSE_PATH)
	if(DEFINED ENV{COMMONLIB_SSE_PATH} AND EXISTS "$ENV{COMMONLIB_SSE_PATH}/CMakeLists.txt")
		set(COMMONLIB_SSE_PATH "$ENV{COMMONLIB_SSE_PATH}")
	elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG/CMakeLists.txt")
		set(COMMONLIB_SSE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG")
	else()
		message(FATAL_ERROR "CommonLibSSE-NG not found. Initialize the extern/CommonLibSSE-NG submodule or pass -DCOMMONLIB_SSE_PATH=<path>.")
	endif()
endif()

if(MSVC)
	cmake_path(NORMAL_PATH CMAKE_CURRENT_SOURCE_DIR OUTPUT_VARIABLE _tf_src_norm)
	cmake_path(NORMAL_PATH COMMONLIB_SSE_PATH OUTPUT_VARIABLE _tf_clib_norm)
	file(TO_NATIVE_PATH "${_tf_src_norm}/" _tf_src_win)
	file(TO_NATIVE_PATH "${_tf_clib_norm}/" _tf_clib_win)
	add_compile_options("/d1trimfile:${_tf_src_win}" "/d1trimfile:${_tf_clib_win}")
endif()

set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_XBYAK ON CACHE BOOL "" FORCE)
add_subdirectory(${COMMONLIB_SSE_PATH} commonlib EXCLUDE_FROM_ALL)

add_library(TalkFraming SHARED
	src/main.cpp
	src/Conversation.cpp
	src/Director.cpp
	src/Hooks.cpp
	src/PlayerBody.cpp
	src/Settings.cpp
	src/Shot.cpp
	src/Sight.cpp)
target_include_directories(TalkFraming PRIVATE src)
target_compile_definitions(TalkFraming PRIVATE TALKFRAMING_VERSION="${PROJECT_VERSION}" NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(TalkFraming PRIVATE /W4 /permissive- /Zc:preprocessor /utf-8 /wd4100 /wd4324)
target_link_options(TalkFraming PRIVATE /DEBUG:FULL /PDBALTPATH:TalkFraming.pdb)
target_precompile_headers(TalkFraming PRIVATE src/PCH.h)
target_link_libraries(TalkFraming PRIVATE CommonLibSSE::CommonLibSSE)

# The picture holds no game code, so it is tested here without Skyrim.
add_executable(shot_test tests/shot_test.cpp src/Shot.cpp)
target_include_directories(shot_test PRIVATE src)
target_compile_options(shot_test PRIVATE /W4 /permissive- /utf-8)
