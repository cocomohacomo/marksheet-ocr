cmake_minimum_required(VERSION 3.20)
project(marksheet_ocr VERSION 0.1.0 LANGUAGES C CXX)

option(MSOCR_BUILD_TESTS "Build the native test suite" ON)
option(MSOCR_BUILD_SHARED "Build a shared library" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSOCR_BUILD_SHARED)
  set(MSOCR_LIBRARY_TYPE SHARED)
else()
  set(MSOCR_LIBRARY_TYPE STATIC)
endif()

add_library(msocr ${MSOCR_LIBRARY_TYPE} src/msocr.cpp)
target_include_directories(msocr
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
         $<INSTALL_INTERFACE:include>
)
target_compile_definitions(msocr
  PRIVATE MSOCR_BUILDING_LIBRARY
  PUBLIC $<$<BOOL:${MSOCR_BUILD_SHARED}>:MSOCR_SHARED>
)
if(MSVC)
  target_compile_options(msocr PRIVATE /W4 /permissive- /EHsc)
else()
  target_compile_options(msocr PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(MSOCR_BUILD_TESTS)
  enable_testing()
  add_executable(msocr_tests tests/test_omr.cpp)
  target_link_libraries(msocr_tests PRIVATE msocr)
  add_test(NAME msocr_tests COMMAND msocr_tests)

  add_executable(msocr_c_api_test tests/test_c_api.c)
  target_link_libraries(msocr_c_api_test PRIVATE msocr)
  set_property(TARGET msocr_c_api_test PROPERTY LINKER_LANGUAGE CXX)
  add_test(NAME msocr_c_api_test COMMAND msocr_c_api_test)
endif()

include(GNUInstallDirs)
install(TARGETS msocr
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
