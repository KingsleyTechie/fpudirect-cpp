cmake_minimum_required(VERSION 3.16)
project(fpudirect
        VERSION 1.0.0
        DESCRIPTION "Direct access to the x86_64 floating point unit from C++"
        HOMEPAGE_URL "https://github.com/KingsleyTechie/fpudirect-cpp"
        LANGUAGES CXX)

option(FPUDIRECT_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(FPUDIRECT_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})

add_library(fpudirect INTERFACE)
add_library(fpudirect::fpudirect ALIAS fpudirect)
target_include_directories(fpudirect INTERFACE
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_compile_features(fpudirect INTERFACE cxx_std_17)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
install(TARGETS fpudirect EXPORT fpudirectTargets)
install(DIRECTORY include/fpudirect DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT fpudirectTargets NAMESPACE fpudirect:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/fpudirect)
file(WRITE ${PROJECT_BINARY_DIR}/fpudirectConfig.cmake
     "include(\"\${CMAKE_CURRENT_LIST_DIR}/fpudirectTargets.cmake\")\n")
write_basic_package_version_file(${PROJECT_BINARY_DIR}/fpudirectConfigVersion.cmake
  COMPATIBILITY SameMajorVersion ARCH_INDEPENDENT)
install(FILES ${PROJECT_BINARY_DIR}/fpudirectConfig.cmake ${PROJECT_BINARY_DIR}/fpudirectConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/fpudirect)

set(FPUDIRECT_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

if(FPUDIRECT_BUILD_TESTS)
  enable_testing()
  find_package(Threads REQUIRED)
  foreach(t test_directed test_interval test_environment)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} PRIVATE fpudirect Threads::Threads)
    target_compile_options(${t} PRIVATE ${FPUDIRECT_WARNINGS})
    add_test(NAME ${t} COMMAND ${t})
    add_test(NAME ${t}_sse2 COMMAND ${t})
    set_tests_properties(${t}_sse2 PROPERTIES ENVIRONMENT "FPUDIRECT_NO_AVX512=1")
  endforeach()
endif()

if(FPUDIRECT_BUILD_EXAMPLES)
  foreach(e clearance_bounds flag_monitor rounding_scope)
    add_executable(example_${e} examples/${e}.cpp)
    target_link_libraries(example_${e} PRIVATE fpudirect)
    target_compile_options(example_${e} PRIVATE ${FPUDIRECT_WARNINGS})
  endforeach()
endif()
