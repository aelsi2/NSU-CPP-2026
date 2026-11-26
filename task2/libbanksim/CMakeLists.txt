add_library(LibBankSim OBJECT)

target_sources(
  LibBankSim
  PRIVATE
    src/Data.cpp
    src/Model.cpp
    src/Database.cpp
    src/Printer.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS include
    FILES
      include/LibBankSim/Data.hpp
      include/LibBankSim/Model.hpp
      include/LibBankSim/Database.hpp
      include/LibBankSim/Printer.hpp
      include/LibBankSim/Reader.hpp
)

#add_subdirectory(test)
