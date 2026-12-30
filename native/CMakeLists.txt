cmake_minimum_required(VERSION 3.24)
project(LivingStarfield LANGUAGES CXX)

# The density breaking-point test build (Docs/PLAN-DENSITY-CHANCES.md 6). Off in the release build; never shipped.
option(LS_DEV_DENSITYTEST "Build the dev DLL with the density test observer seats compiled in" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

set(LS_WARNINGS "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/wd4324;/permissive-;/utf-8;/EHsc>")

# The release patches code only through core/Seats.cpp (build.sh checks which sources may).
add_library(LivingStarfield SHARED
	src/Main.cpp
	src/core/AddressLibrary.cpp
	src/core/Checks.cpp
	src/core/GroupRows.cpp
	src/core/LandRows.cpp
	src/core/Log.cpp
	src/core/Notice.cpp
	src/core/PatchBytes.cpp
	src/core/PatchMemory.cpp
	src/core/PresenceRows.cpp
	src/core/ResetRows.cpp
	src/core/RuleRows.cpp
	src/core/Seats.cpp
	src/core/SiteRows.cpp
	src/core/SpineRows.cpp
	src/core/Thunks.cpp
	src/core/TravelRows.cpp
	src/presence/Gate.cpp
	src/presence/PresenceSeats.cpp
	src/presence/State.cpp
	src/save/CampaignId.cpp
	src/save/CoSaveRead.cpp
	src/save/CoSaveWrite.cpp
	src/save/FormDisk.cpp
	src/save/Retention.cpp
	src/save/SaveFiles.cpp
	src/save/SaveSeats.cpp
	src/save/Session.cpp
	src/save/readers/V1.cpp
	src/sites/Backfill.cpp
	src/sites/Create.cpp
	src/sites/Discovery.cpp
	src/sites/Guards.cpp
	src/sites/Ledger.cpp
	src/sites/Limit.cpp
	src/sites/MapView.cpp
	src/sites/Reconcile.cpp
	src/sites/Reflag.cpp
	src/sites/SiteSeats.cpp
	src/sites/Touch.cpp
	src/sites/Travel.cpp
	src/spine/Spine.cpp
	src/spine/SpineSeats.cpp
	src/spine/Store.cpp
	src/spine/Systems.cpp
	src/spine/Tick.cpp
	src/travel/LandSeats.cpp
	src/travel/Landing.cpp
	src/travel/Rules.cpp
	src/travel/TravelSeats.cpp
	src/travel/Watcher.cpp
	src/settings/Apply.cpp
	src/settings/Options.cpp
)
target_include_directories(LivingStarfield PRIVATE src/core src/game src/frame src/presence src/save src/settings src/sites src/spine src/travel)
target_include_directories(LivingStarfield SYSTEM PRIVATE third_party/sfse)
target_compile_definitions(LivingStarfield PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_compile_options(LivingStarfield PRIVATE ${LS_WARNINGS})
target_link_libraries(LivingStarfield PRIVATE shell32 ole32 bcrypt)
# Reproducible DLL: the same sources give the same bytes.
target_compile_options(LivingStarfield PRIVATE /Brepro)
target_link_options(LivingStarfield PRIVATE /Brepro)
if(LS_DEV_DENSITYTEST)
	target_sources(LivingStarfield PRIVATE
		src/dev/AutoRun.cpp
		src/dev/ConsoleOrders.cpp
		src/dev/ConsolePeek.cpp
		src/dev/DensityTest.cpp
		src/dev/DevSeats.cpp
		src/dev/DevTable.cpp
		src/dev/Landing.cpp
		src/dev/SiteCheck.cpp
		src/dev/TravelCheck.cpp
		src/dev/W6Run.cpp
	)
	target_include_directories(LivingStarfield PRIVATE src/dev)
	target_compile_definitions(LivingStarfield PRIVATE LS_DEV_DENSITYTEST=1 PSAPI_VERSION=2)
endif()

# Loads the finished DLL into a stand-in for the game. Linked away from the game's preferred address.
add_executable(LoadTest tests/LoadTest.cpp)
target_include_directories(LoadTest SYSTEM PRIVATE third_party/sfse)
target_include_directories(LoadTest PRIVATE src/presence)
target_compile_definitions(LoadTest PRIVATE UNICODE _UNICODE NOMINMAX)
target_compile_options(LoadTest PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/EHsc>")
target_link_options(LoadTest PRIVATE /BASE:0x7F0000000 /DYNAMICBASE:NO)
target_link_libraries(LoadTest PRIVATE shell32 ole32)
if(LS_DEV_DENSITYTEST)
	# The automated run and the landing request once more, inside the test: for a state the DLL never reaches by itself.
	target_sources(LoadTest PRIVATE src/dev/AutoRun.cpp src/dev/Landing.cpp src/dev/SiteCheck.cpp src/travel/Landing.cpp)
	target_include_directories(LoadTest PRIVATE src/core src/dev src/game src/frame src/settings src/travel)
	target_compile_definitions(LoadTest PRIVATE LS_DEV_DENSITYTEST=1)
endif()
