# Wrapper project for the Mayhem layer: builds upstream's spotify-qt-lib (lib/) without the GUI,
# plus the fuzz harnesses (FUZZ=ON) or upstream's doctest suite (USE_TESTS=ON).
cmake_minimum_required(VERSION 3.16)
project(spotify-qt-mayhem LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# As upstream's top level: lib/ has QObject classes (moc), and AUTOMOC is also what gives the
# header-only lib/thirdparty target its one source.
set(CMAKE_AUTOMOC ON)

# lib/CMakeLists.txt relies on the top-level project having found Qt and set QT_VERSION_MAJOR.
find_package(Qt6 COMPONENTS Core Network REQUIRED)
set(QT_VERSION_MAJOR 6)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../lib lib)

option(FUZZ "Build the fuzz harnesses" OFF)
set(FUZZ_ENGINE "-fsanitize=fuzzer" CACHE STRING "libFuzzer link flag")
set(STANDALONE_MAIN "" CACHE FILEPATH "StandaloneFuzzTargetMain.c")
set(LSAN_OFF "${CMAKE_CURRENT_SOURCE_DIR}/lsan_off.cc" CACHE FILEPATH "TU that turns LeakSanitizer off (linked into every fuzz binary)")
set(FUZZ_OUT "${CMAKE_BINARY_DIR}" CACHE PATH "Where fuzz binaries go")
set(FUZZERS
	fuzz_spotify_json fuzz_spotify_state_json fuzz_lyrics_json fuzz_settings
	fuzz_json_cache fuzz_uri fuzz_qt_responses fuzz_gh_ddg_json fuzz_strings)

if (FUZZ)
	add_library(lsan_off OBJECT ${LSAN_OFF})
	add_library(standalone_main OBJECT ${STANDALONE_MAIN})
	foreach (f ${FUZZERS})
		foreach (kind fuzz standalone)
			if (kind STREQUAL "fuzz")
				set(t ${f})
			else ()
				set(t ${f}-standalone)
			endif ()
			add_executable(${t} harnesses/${f}.cpp $<TARGET_OBJECTS:lsan_off>)
			if (kind STREQUAL "fuzz")
				target_link_options(${t} PRIVATE ${FUZZ_ENGINE})
			else ()
				target_sources(${t} PRIVATE $<TARGET_OBJECTS:standalone_main>)
			endif ()
			target_link_libraries(${t} PRIVATE spotify-qt-lib Qt6::Core Qt6::Network)
			set_target_properties(${t} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${FUZZ_OUT})
		endforeach ()
	endforeach ()
endif ()
