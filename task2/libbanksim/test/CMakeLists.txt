find_package(GTest REQUIRED)

add_executable(
  LibBanksimTest
  main.cpp
)
target_include_directories(LibBanksimTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

set_target_properties(LibBanksimTest PROPERTIES OUTPUT_NAME "libbanksim_test")


target_link_libraries(
  LibBanksimTest
  PRIVATE 
    LibBanksim
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(LibBanksimTest)
