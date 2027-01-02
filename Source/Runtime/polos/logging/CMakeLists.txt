polos_sources(
    logger.cpp
)

if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # GCC 14 emits a false-positive -Wnull-dereference inside Quill's BackendWorker.h when inlining std::unique_ptr.
    set_source_files_properties(
        "${CMAKE_CURRENT_SOURCE_DIR}/logger.cpp"
            TARGET_DIRECTORY polos
            PROPERTIES
                COMPILE_OPTIONS "-Wno-null-dereference"
    )
endif()

polos_tests(
    logging
        SOURCES test/logger_test.cpp
)
