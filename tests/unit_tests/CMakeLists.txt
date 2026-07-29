add_executable(agent_runtime_tests
    agent_runtime_tests.cpp
)

target_link_libraries(agent_runtime_tests PRIVATE
    zeta_agent::core
)

if(TARGET cxx_options)
    target_link_libraries(agent_runtime_tests PRIVATE cxx_options)
endif()

add_test(NAME agent_runtime_tests COMMAND agent_runtime_tests)
