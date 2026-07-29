add_library(zeta_agent_core STATIC
    agent_runtime.cpp
    tool_registry.cpp
)
add_library(zeta_agent::core ALIAS zeta_agent_core)

set_target_properties(zeta_agent_core PROPERTIES
    OUTPUT_NAME zeta_agent_core
)

target_include_directories(zeta_agent_core
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(zeta_agent_core PUBLIC
    zpp::zpp
)

if(TARGET cxx_options)
    target_link_libraries(zeta_agent_core PRIVATE cxx_options)
endif()
