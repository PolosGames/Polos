polos_sources(
    engine_layer.cpp
    engine.cpp
    main_loop.cpp
)

# MainLoop and SystemRegistry are internal to the runtime library.
polos_tests(
    core
        SOURCES
            test/main_loop_test.cpp
            main_loop.cpp
            ../ecs/system_registry.cpp
)

if (BUILD_TESTS AND BUILD_INTEGRATION_TESTS)
    add_executable(
        it-engine-smoke
            test/engine_integration_test.cpp
    )
    target_link_libraries(
        it-engine-smoke
            PRIVATE polos::polos GTest::gtest_main
    )
    target_compile_definitions(
        it-engine-smoke
            PRIVATE PL_LOGGER_TYPE=App
    )
    set_target_properties(
        it-engine-smoke
            PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/integration"
    )

    set(SMOKE_RESOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/integration/Resources")
    configure_file(test/integration/resources.yaml "${SMOKE_RESOURCE_DIR}/resources.yaml" COPYONLY)
    add_custom_target(
        it-engine-smoke-shaders
            COMMAND ${CMAKE_COMMAND} -E make_directory "${SMOKE_RESOURCE_DIR}/Shaders"
            COMMAND ${CMAKE_COMMAND} -E copy_directory "${POLOS_ENGINE_SHADERS_DIR}" "${SMOKE_RESOURCE_DIR}/Shaders"
            DEPENDS compile_shaders
            VERBATIM
    )
    add_dependencies(it-engine-smoke it-engine-smoke-shaders)

    gtest_add_tests(TARGET it-engine-smoke TEST_LIST INTEGRATION_TESTS
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/integration")
    set_tests_properties(${INTEGRATION_TESTS} PROPERTIES
        LABELS it RUN_SERIAL ON TIMEOUT 30
        FAIL_REGULAR_EXPRESSION "Validation Error;VUID-")
endif()
