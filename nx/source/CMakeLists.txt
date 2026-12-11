
add_subdirectory(kernel)
add_subdirectory(runtime)
add_subdirectory(crypto)
add_subdirectory(services)

if (NINTENDO_SWITCH STREQUAL 1)
    add_subdirectory(applets)
    add_subdirectory(audio)
    add_subdirectory(nvidia)
    add_subdirectory(display)
endif()
