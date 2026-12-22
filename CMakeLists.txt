cmake_minimum_required(VERSION 3.19)
set(CMAKE_C_STANDARD 11)

file(TO_CMAKE_PATH "$ENV{PLAYDATE_SDK_PATH}" SDK)
if (NOT EXISTS "${SDK}/C_API")
	message(FATAL_ERROR "SDK not found; set PLAYDATE_SDK_PATH")
endif()

set(CMAKE_CONFIGURATION_TYPES "Debug;Release")
set(PLAYDATE_GAME_NAME pinball)
set(PLAYDATE_GAME_DEVICE pinball_DEVICE)
project(${PLAYDATE_GAME_NAME} C ASM)

set(GAME_SOURCES src/main.c src/table.c src/physics.c src/render.c src/sound.c)

if (TOOLCHAIN STREQUAL "armgcc")
	add_executable(${PLAYDATE_GAME_DEVICE} ${GAME_SOURCES})
else()
	add_library(${PLAYDATE_GAME_NAME} SHARED ${GAME_SOURCES})
	add_executable(table_test tests/table_test.c src/table.c src/physics.c)
	target_include_directories(table_test PRIVATE src)
endif()

include(${SDK}/C_API/buildsupport/playdate_game.cmake)
