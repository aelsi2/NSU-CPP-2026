find_package(GTest REQUIRED)

add_executable(
  LibBankSimTest
  main.cpp
  Model.cpp
  AccountDatabase.cpp
)
target_include_directories(LibBankSimTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(LibBankSimTest PRIVATE src)

set_target_properties(LibBankSimTest PROPERTIES OUTPUT_NAME "libbanksim_test")


target_link_libraries(
  LibBankSimTest
  PRIVATE 
    LibBankSim
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(LibBankSimTest)
