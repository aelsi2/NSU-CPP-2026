add_executable(BankSim)
set_target_properties(BankSim PROPERTIES OUTPUT_NAME "bank-sim")

target_sources(BankSim
  PRIVATE
    src/main.cpp
)

target_link_libraries(BankSim
  PRIVATE 
    LibBankSim
)
