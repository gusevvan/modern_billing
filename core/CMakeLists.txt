# T0 scope only: PluginLoader + PluginRegistry (no HTTP/session/router yet — those are T1-T3).

add_library(billing_core STATIC src/plugin_loader.cpp src/plugin_registry.cpp)

target_include_directories(billing_core PUBLIC include)

target_link_libraries(billing_core PUBLIC billing_sdk project_options)
target_link_libraries(billing_core PRIVATE ${CMAKE_DL_LIBS})
