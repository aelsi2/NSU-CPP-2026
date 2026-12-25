add_executable(WareSim)
set_target_properties(WareSim PROPERTIES OUTPUT_NAME "waresim")

target_sources(WareSim
  PRIVATE
    src/main.cpp
)

target_link_libraries(WareSim 
  PRIVATE 
    LibWareSim
)
