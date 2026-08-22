# T0: PluginLoader + PluginRegistry. T1: HttpServer. T2: SessionStore (Router still doesn't
# exist — T3).

add_library(billing_core STATIC
    src/plugin_loader.cpp
    src/plugin_registry.cpp
    src/http_server.cpp
    src/session_store.cpp
)

target_include_directories(billing_core PUBLIC include)

target_link_libraries(billing_core PUBLIC billing_sdk project_options)
target_link_libraries(billing_core PRIVATE ${CMAKE_DL_LIBS})

add_executable(core src/main.cpp)
target_link_libraries(core PRIVATE billing_core project_options)
