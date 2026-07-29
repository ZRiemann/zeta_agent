add_executable(zeta_agent_cli
    main.cpp
)

target_link_libraries(zeta_agent_cli PRIVATE
    zeta_agent::core
    zpp::zpp
)

if(TARGET cxx_options)
    target_link_libraries(zeta_agent_cli PRIVATE cxx_options)
endif()

if(COMMAND add_run_target)
    add_run_target(zeta_agent_cli ARGS
        "Describe the current zeta_agent scaffold."
    )
endif()
