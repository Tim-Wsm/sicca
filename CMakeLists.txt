cmake_minimum_required(VERSION 3.7)
project(SiCCA)

execute_process(
    COMMAND bash -c "cat /proc/cpuinfo | grep -m 1 -o -e 'i[3,5,7,9]\-[^ ]*' -e 'E[3,5,7]\-[^ ]* v[^ ]*' | tr 'a-z' 'A-Z' | tr '-' '_' | tr ' ' '_'"
    OUTPUT_VARIABLE cpu_model
)
string(STRIP ${cpu_model} cpu_model)

execute_process(
    COMMAND bash -c "echo $(grep ^cpu\\scores /proc/cpuinfo | uniq | grep -o '[0-9]')"
    OUTPUT_VARIABLE physical_core_count
)
string(STRIP ${physical_core_count} physical_core_count)

cmake_host_system_information(RESULT physical_core_count QUERY NUMBER_OF_PHYSICAL_CORES)

message("\nPreparing build for cpu model " ${cpu_model} " with " ${physical_core_count} " physical cores\n")
add_definitions(-DPHYSICAL_CORE_COUNT=${physical_core_count} -DCPU_NAME="${cpu_model}" -D${cpu_model})

set(CMAKE_EXPORT_COMPILE_COMMANDS on)

# header files
include_directories(
  src/exploits
  src/channel
  tests 
  bench
  bench/speed/
  bench/packet_loss/
)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# --------------------------------- Main ------------------------------------------------
file(GLOB_RECURSE sources src/main.cpp src/**/*.cpp tests/misc.cpp)
add_executable(SiCCA.out ${sources})
target_compile_options(SiCCA.out PUBLIC -std=c++17 -Wall -Wextra -O3 -fno-exceptions)

set_target_properties(SiCCA.out PROPERTIES
  CMAKE_CXX_STANDARD 17
  CMAKE_CXX_STANDARD_REQUIRED ON
  CMAKE_CXX_EXTENSIONS OFF
)

target_link_libraries(SiCCA.out PUBLIC
  Threads::Threads 
  dl
)

# --------------------------------- Benchmarks ------------------------------------------

file(GLOB_RECURSE bench_sources bench/*.cpp bench/**/*.cpp src/**/*.cpp tests/misc.cpp)
add_executable(bench.out ${bench_sources})
target_compile_options(bench.out PUBLIC -std=c++17 -Wall -Wextra -g -O3 -fno-exceptions -ftemplate-depth=2048)

set_target_properties(bench.out PROPERTIES
  CMAKE_CXX_STANDARD 1z
  CMAKE_CXX_STANDARD_REQUIRED ON
  CMAKE_CXX_EXTENSIONS OFF
)

target_link_libraries(bench.out PUBLIC
  Threads::Threads 
  dl
)


# --------------------------------- Tests -----------------------------------------------

# Download and unpack googletest at configure time
# configure_file(googletest.cmake lib/googletest/googletest-download/CMakeLists.txt)
# execute_process(COMMAND ${CMAKE_COMMAND} -G "${CMAKE_GENERATOR}" .
#   RESULT_VARIABLE result
#   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/lib/googletest/googletest-download 
#   )
# if(result)
#   message(FATAL_ERROR "CMake step for googletest failed: ${result}")
# endif()
# execute_process(COMMAND ${CMAKE_COMMAND} --build .
#   RESULT_VARIABLE result
#   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/lib/googletest/googletest-download )
# if(result)
#   message(FATAL_ERROR "Build step for googletest failed: ${result}")
# endif()
# 
# # Prevent overriding the parent project's compiler/linker
# # settings on Windows
# set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# 
# # Add googletest directly to our build. This defines
# # the gtest and gtest_main targets.
# add_subdirectory(${CMAKE_BINARY_DIR}/lib/googletest/googletest-src
#                  ${CMAKE_BINARY_DIR}/lib/googletest/googletest-build
#                  EXCLUDE_FROM_ALL)
# 
# # build tests
# file(GLOB_RECURSE test_sources tests/*.cpp tests/**/*.cpp src/**/*.cpp bench/benchmark_misc.cpp)
# add_executable(tests.out ${test_sources})
# target_compile_options(tests.out PUBLIC -std=c++17 -Wall -Wextra -g -O3 -fno-exceptions)
# 
# set_target_properties(tests.out PROPERTIES
#   CMAKE_CXX_STANDARD 17
#   CMAKE_CXX_STANDARD_REQUIRED ON
#   CMAKE_CXX_EXTENSIONS OFF
# )
# 
# find_package (Threads REQUIRED)
# target_link_libraries(tests.out PUBLIC 
#   gtest
#   Threads::Threads 
#   dl
# )

# --------------------------------- Clean -----------------------------------------------
add_custom_target(clean-cmake-files
   COMMAND ${CMAKE_COMMAND} -P clean-all.cmake
)

add_custom_target(clean-all
   COMMAND ${CMAKE_BUILD_TOOL} clean
   COMMAND ${CMAKE_COMMAND} -P clean-all.cmake
)

# --------------------------------- clang-tidy-----------------------------------------------
find_program(CLANG_TIDY clang-tidy)
if(NOT CLANG_TIDY)
	message(STATUS "Did not find clang-tidy, target tidy is disabled.")
else()
	if ("${CMAKE_CXX_COMPILER_ID}" MATCHES "Clang") # Matches "Clang" and "AppleClang"
		if (CMAKE_CXX_COMPILER_VERSION VERSION_GREATER 5)
			message(STATUS "Please enable readability-redundant-member-init (disabled due to #32966)")
		endif()
	endif()

	set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
	set(CLANG_TIDY_CHECKS "*")

	# removed checks
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-llvm-header-guard")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-google-readability-todo")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-readability-else-after-return")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-cppcoreguidelines-pro-type-reinterpret-cast")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-cppcoreguidelines-pro-bounds-constant-array-index")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-hicpp-no-assembler")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-fuchsia-default-arguments")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-google-runtime-references")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-cppcoreguidelines-pro-bounds-pointer-arithmetic")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-hicpp-signed-bitwise")
	set(CLANG_TIDY_CHECKS "${CLANG_TIDY_CHECKS},-fuchsia-overloaded-operator")


	set(CLANG_TIDY_CHECKS "-checks='${CLANG_TIDY_CHECKS}'")

	add_custom_target(tidy
		COMMAND ${CLANG_TIDY} -header-filter='.*' ${CLANG_TIDY_CHECKS} ${sources} -- -Isrc/exploits -Isrc/channel -DI5_6500 -std=c++17
		WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/
	)
	message(STATUS "Enabled checks for clang-tidy: ${CLANG_TIDY_CHECKS}")

endif()

# --------------------------------- clang-format -----------------------------------------------
find_program(CLANG_FORMAT clang-format)
if(NOT CLANG_FORMAT)
	message(STATUS "Did not find clang-format, target format is disabled.")
else()
	message(STATUS "Found clang-format, use \"make format\" to run it.")
	
	add_custom_target(format
		COMMAND find ./ -iname "*.h" -o -iname "*.tpp" -o -iname "*.cpp" | xargs ${CLANG_FORMAT} -style=file -i -verbose
		WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/
	)
endif()


# --------------------------------- doxygen ----------------------------------------------------
find_package(Doxygen)
option(BUILD_DOCUMENTATION "Create and install the HTML based API documentation (requires Doxygen)" ${DOXYGEN_FOUND})

if(BUILD_DOCUMENTATION)
    if(NOT DOXYGEN_FOUND)
        message(FATAL_ERROR "Doxygen is needed to build the documentation.")
    endif()

    set(doxyfile_in ${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile.in)
    set(doxyfile ${CMAKE_CURRENT_BINARY_DIR}/docs/Doxyfile.out)
    set(doxy_main_page ${CMAKE_CURRENT_SOURCE_DIR}/README.md)

    configure_file(${doxyfile_in} ${doxyfile} @ONLY)

    add_custom_target(doc
        COMMAND ${DOXYGEN_EXECUTABLE} ${doxyfile}
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/docs
        COMMENT "Generating API documentation with Doxygen"
        VERBATIM)

    install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/docs/html DESTINATION ${CMAKE_CURRENT_SOURCE_DIR}/docs/)
endif()
