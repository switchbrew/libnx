#define NX_SERVICE_ASSUME_NON_DOMAIN
#include "service_guard.h"
#include "runtime/hosversion.h"
#include "services/audu.h"

static Result _auduGetService(Service* srv_out, u32 cmd_id) {
    Result rc=0;
    Service srv;

    rc = smGetService(&srv, "aud:u");
    if (R_SUCCEEDED(rc)) {
        rc = serviceDispatch(&srv, cmd_id,
            .out_num_objects = 1,
            .out_objects = srv_out,
        );
    }

    return rc;
}

Result auduGetAudioInManager(Service* srv_out) {
    return _auduGetService(srv_out, 0);
}

Result auduGetAudioOutManager(Service* srv_out) {
    return _auduGetService(srv_out, 1);
}

Result auduGetAudioRendererManager(Service* srv_out) {
    return _auduGetService(srv_out, 2);
}

Result auduGetSpatialDownmixOutputModeManager(Service* srv_out) {
    return _auduGetService(srv_out, 3);
}

Result auduGetKaraokeService(Service* srv_out) {
    if (hosversionBefore(21,0,0))
        return MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer);

    return _auduGetService(srv_out, 4);
}

