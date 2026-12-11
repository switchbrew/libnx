
target_sources(${PROJECT_NAME} PRIVATE
    address_space.c
    channel.c
    fence.c
    gpu.c
    gpu_channel.c
    map.c

    ioctl/nvchannel.c
    ioctl/nvhost-as-gpu.c
    ioctl/nvhost-ctrl-gpu.c
    ioctl/nvhost-ctrl.c
    ioctl/nvmap.c
)
