# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "/home/mswailem/personal_projects/popDyn/deps/HDF5-1.14.6")
  file(MAKE_DIRECTORY "/home/mswailem/personal_projects/popDyn/deps/HDF5-1.14.6")
endif()
file(MAKE_DIRECTORY
  "/home/mswailem/personal_projects/popDyn/web_build/_deps/libhdf5-wasm-build"
  "/home/mswailem/personal_projects/popDyn/web_build/_deps/libhdf5-wasm-subbuild/libhdf5-wasm-populate-prefix"
  "/home/mswailem/personal_projects/popDyn/web_build/_deps/libhdf5-wasm-subbuild/libhdf5-wasm-populate-prefix/tmp"
  "/home/mswailem/personal_projects/popDyn/web_build/_deps/libhdf5-wasm-subbuild/libhdf5-wasm-populate-prefix/src/libhdf5-wasm-populate-stamp"
  "/home/mswailem/personal_projects/popDyn/web_build/_deps/libhdf5-wasm-subbuild/libhdf5-wasm-populate-prefix/src"
  "/home/mswailem/personal_projects/popDyn/web_build/_deps/libhdf5-wasm-subbuild/libhdf5-wasm-populate-prefix/src/libhdf5-wasm-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/mswailem/personal_projects/popDyn/web_build/_deps/libhdf5-wasm-subbuild/libhdf5-wasm-populate-prefix/src/libhdf5-wasm-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/mswailem/personal_projects/popDyn/web_build/_deps/libhdf5-wasm-subbuild/libhdf5-wasm-populate-prefix/src/libhdf5-wasm-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
