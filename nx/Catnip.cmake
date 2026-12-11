catnip_package(libnx DEFAULT ALL)

catnip_add_preset(nx_release TOOLSET Switch  BUILD_TYPE Release)
catnip_add_preset(nx_debug   TOOLSET Switch  BUILD_TYPE Debug)

catnip_add_preset(oz_release TOOLSET Switch2 BUILD_TYPE Release)
catnip_add_preset(oz_debug   TOOLSET Switch2 BUILD_TYPE Debug)
