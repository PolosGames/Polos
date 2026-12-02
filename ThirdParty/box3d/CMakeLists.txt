cpmaddpackage(
    NAME box3d
    VERSION 0.1.0
    URL https://codeload.github.com/erincatto/box3d/tar.gz/refs/tags/v0.1.0
    URL_HASH SHA256=df232c7618c0d0d3927b798044559ee56eabadeb9d8ff9dc526d4b384d7b415d
    SYSTEM YES
    EXCLUDE_FROM_ALL YES
)

# Box3D defaults to the static CRT on MSVC. Match the Polos runtime.
if (MSVC)
    if (DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
        set_property(TARGET box3d PROPERTY MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
    else()
        set_property(TARGET box3d PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    endif()
endif()

install(FILES "${box3d_SOURCE_DIR}/LICENSE"
    DESTINATION "${POLOS_INSTALL_DIR}/licenses/box3d"
    COMPONENT Runtime
)
