cmake_minimum_required(VERSION 2.8.2)

project(googletest-download NONE)

include(ExternalProject)
ExternalProject_Add(googletest
  GIT_REPOSITORY    https://github.com/google/googletest.git
  GIT_TAG           b8e2562086ef326a4a88089f85b29ce7b6f9464b
  SOURCE_DIR        "${CMAKE_BINARY_DIR}/lib/googletest/googletest-src"
  BINARY_DIR        "${CMAKE_BINARY_DIR}/lib/googletest/googletest-build"
  CONFIGURE_COMMAND ""
  BUILD_COMMAND     ""
  INSTALL_COMMAND   ""
  TEST_COMMAND      ""
)
