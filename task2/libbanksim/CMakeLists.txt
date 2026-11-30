add_library(LibBankSim OBJECT)

target_sources(
  LibBankSim
  PRIVATE
    src/Data.cpp
    src/Model.cpp
    src/AccountDatabase.cpp
    src/Coeffs.cpp
    src/Printer.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS include
    FILES
      include/LibBankSim/Data.hpp
      include/LibBankSim/Model.hpp
      include/LibBankSim/AccountDatabase.hpp
      include/LibBankSim/Coeffs.hpp
      include/LibBankSim/TransactionLog.hpp
      include/LibBankSim/Printer.hpp
      include/LibBankSim/Reader.hpp
)

#add_subdirectory(test)
