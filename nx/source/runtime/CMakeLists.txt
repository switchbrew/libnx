
target_sources(${PROJECT_NAME} PRIVATE
    switch_crt0.s
    readtp.s
    exception.s
    ../arm/cache.s

    alloc.c
    argv.c
    diag.c
    dynamic.c
    env.c
    hosversion.c
    init.c
    newlib.c

    util/inet_addr.c

    util/utf/decode_utf16.c
    util/utf/decode_utf8.c
    util/utf/encode_utf16.c
    util/utf/encode_utf8.c
    util/utf/utf16_to_utf32.c
    util/utf/utf16_to_utf8.c
    util/utf/utf32_to_utf16.c
    util/utf/utf32_to_utf8.c
    util/utf/utf8_to_utf16.c
    util/utf/utf8_to_utf32.c
)

if (NINTENDO_SWITCH STREQUAL 1)
    target_sources(${PROJECT_NAME} PRIVATE
        nacp.c
        nxlink.c
        nxlink_stdio.c
        pad.c
        resolver.c
        btdev.c
        ringcon.c

        devices/console.c
        devices/console_debug.c
        devices/console_sw.c
        devices/convert_errno.c
        devices/fs_dev.c
        devices/path_buf.c
        devices/romfs_dev.c
        devices/socket.c
        devices/usb_comms.c
    )
elseif (NINTENDO_SWITCH STREQUAL 2)
    target_sources(${PROJECT_NAME} PRIVATE
        # ...
    )
endif()
