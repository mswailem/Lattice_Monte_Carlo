cmake_minimum_required(VERSION 3.15)
project(population_dynamics)

# --- Configuration ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")
include(FetchContent)

# --- Dependencies ---
add_library(cxxopts INTERFACE)
target_include_directories(cxxopts INTERFACE lib/cxxopts/)

add_library(spdlog INTERFACE)
target_include_directories(spdlog INTERFACE lib/spdlog/include)

target_compile_definitions(spdlog INTERFACE SPDLOG_HEADER_ONLY)

# --- WebAssembly Target ---
if (CMAKE_TOOLCHAIN_FILE AND CMAKE_TOOLCHAIN_FILE MATCHES "emsdk")
    # --- WebAssembly Target ---
    message(STATUS "Building for WebAssembly with Emscripten")

	FetchContent_Declare(
		libhdf5-wasm
		SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/deps/HDF5-1.14.6"
	)
	FetchContent_MakeAvailable(libhdf5-wasm)
	set(HDF5_DIR ${libhdf5-wasm_SOURCE_DIR}/cmake)
	find_package(HDF5 REQUIRED CONFIG)
	add_library(highfive INTERFACE)
	target_include_directories(highfive INTERFACE lib/highfive/include)

    add_executable(coagulation_wasm
        examples/coagulation.cpp
        src/Lattice.cpp
        src/Species.cpp
        src/IOHandler.cpp
        src/Reaction.cpp
	)

	target_include_directories(coagulation_wasm PRIVATE include)
    # Link against the targets provided by libhdf5-wasm and our header-only libs
    target_link_libraries(coagulation_wasm hdf5_hl_cpp-static hdf5_cpp-static cxxopts spdlog highfive)

    set_target_properties(coagulation_wasm PROPERTIES
        OUTPUT_NAME "coagulation"
        SUFFIX ".js"
    )
    
    target_link_options(coagulation_wasm PRIVATE
        -O3
        "-sEXPORTED_RUNTIME_METHODS=['FS','callMain']"
        "-sMODULARIZE=1"
        "-sALLOW_MEMORY_GROWTH=1"
    )

else()
	message(STATUS "Building for Native Target")

	add_library(highfive INTERFACE)
	target_include_directories(highfive INTERFACE lib/highfive/include)

	find_package(HDF5 COMPONENTS CXX REQUIRED)

	# --- Source Files ---
	add_executable(coagulation)
	target_sources(coagulation PRIVATE
		examples/coagulation.cpp
		src/Lattice.cpp
		src/Species.cpp
		src/IOHandler.cpp
		src/Reaction.cpp
	)

	add_executable(birth_death)
	target_sources(birth_death PRIVATE
		examples/birth_death.cpp
		src/Lattice.cpp
		src/Species.cpp
		src/IOHandler.cpp
		src/Reaction.cpp
	)

	add_executable(annihilation)
	target_sources(annihilation PRIVATE
		examples/annihilation.cpp
		src/Lattice.cpp
		src/Species.cpp
		src/IOHandler.cpp
		src/Reaction.cpp
	)

	add_executable(pred_prey)
	target_sources(pred_prey PRIVATE
		examples/pred_prey.cpp
		src/Lattice.cpp
		src/Species.cpp
		src/IOHandler.cpp
		src/Reaction.cpp
	)

	add_executable(may_leonard)
	target_sources(may_leonard PRIVATE
		examples/may_leonard.cpp
		src/Lattice.cpp
		src/Species.cpp
		src/IOHandler.cpp
		src/Reaction.cpp
	)

	# --- Linking Libraries ---
	# Link the necessary libraries to each target
	target_include_directories(coagulation PRIVATE include)
	target_include_directories(birth_death PRIVATE include)
	target_include_directories(annihilation PRIVATE include)
	target_include_directories(pred_prey PRIVATE include)
	target_include_directories(may_leonard PRIVATE include)

	target_link_libraries(coagulation PRIVATE cxxopts spdlog HDF5::HDF5 highfive)
	target_link_libraries(birth_death PRIVATE cxxopts spdlog HDF5::HDF5 highfive)
	target_link_libraries(annihilation PRIVATE cxxopts spdlog HDF5::HDF5 highfive)
	target_link_libraries(pred_prey PRIVATE cxxopts spdlog HDF5::HDF5 highfive)
	target_link_libraries(may_leonard PRIVATE cxxopts spdlog HDF5::HDF5 highfive)

endif()
