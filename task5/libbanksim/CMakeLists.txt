add_library(LibBankSim OBJECT)

target_sources(
  LibBankSim
  PRIVATE
    src/AccountDatabase.cpp
    src/AnalyticsTransactionLog.cpp
    src/Analyst.cpp
    src/Bank.cpp
    src/Coeffs.cpp
    src/Data.cpp
    src/Model.cpp
    src/Printer.cpp
    src/Reader.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS include
    FILES
      include/LibBankSim/AccountDatabase.hpp
      include/LibBankSim/Analytics.hpp
      include/LibBankSim/Bank.hpp
      include/LibBankSim/Coeffs.hpp
      include/LibBankSim/Data.hpp
      include/LibBankSim/Bank.hpp
      include/LibBankSim/Events.hpp
      include/LibBankSim/EventLog.hpp
      include/LibBankSim/Model.hpp
      include/LibBankSim/Printer.hpp
      include/LibBankSim/Reader.hpp
      include/LibBankSim/TransactionLog.hpp
)

add_subdirectory(test)
