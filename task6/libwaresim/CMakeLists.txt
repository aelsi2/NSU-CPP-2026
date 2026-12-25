add_library(LibWareSim OBJECT)

target_sources(
  LibWareSim
  PRIVATE
    src/RandomGenerator.cpp
    src/Time.cpp
    src/Loader.cpp
    src/Manager.cpp
    src/OrderDatabase.cpp
    src/ReceivingDock.cpp
    src/ShippingZone.cpp
    src/StorageZone.cpp
    src/TaskScheduler.cpp
    src/Tasks.cpp
    src/Warehouse.cpp
    src/WarehouseConfig.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS include
    FILES
      include/LibWareSim/Time.hpp
      include/LibWareSim/WarehouseConfig.hpp
      include/LibWareSim/Loader.hpp
      include/LibWareSim/Manager.hpp
      include/LibWareSim/OrderDatabase.hpp
      include/LibWareSim/PackingZone.hpp
      include/LibWareSim/ReceivingDock.hpp
      include/LibWareSim/ShippingZone.hpp
      include/LibWareSim/StorageZone.hpp
      include/LibWareSim/TaskScheduler.hpp
      include/LibWareSim/Tasks.hpp
      include/LibWareSim/Warehouse.hpp
)
