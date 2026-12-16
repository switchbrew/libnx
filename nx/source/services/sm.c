#define NX_SERVICE_ASSUME_NON_DOMAIN
#include "service_guard.h"
#include "sf/tipc.h"
#include "runtime/hosversion.h"
#include "runtime/diag.h"

#define MAX_OVERRIDES 32

static union {
    Service cmif;
    TipcService tipc;
} g_smSrv[MAX_OVERRIDES+1];

static struct {
    SmServiceName name;
    Handle handle;
} g_smOverrides[MAX_OVERRIDES];

static Service g_smSmOverrides[MAX_OVERRIDES];

static size_t g_smOverridesNum = 0;
static size_t g_smSmOverridesNum = 0;

static bool _smShouldUseTipc(void) {
    return hosversionIsAtmosphere() || hosversionAtLeast(12,0,0);
}

void smAddOverrideHandle(SmServiceName name, Handle handle) {
    if (g_smOverridesNum == MAX_OVERRIDES)
        diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_TooManyOverrides));

    size_t i = g_smOverridesNum;

    g_smOverrides[i].name   = name;
    g_smOverrides[i].handle = handle;

    g_smOverridesNum++;
}

Handle smGetServiceOverride(SmServiceName name) {
    for (size_t i = 0; i < g_smOverridesNum; i++)
        if (smServiceNamesAreEqual(g_smOverrides[i].name, name))
            return g_smOverrides[i].handle;

    return INVALID_HANDLE;
}

void smAddSmOverrideHandle(Handle handle) {
    if (g_smSmOverridesNum == MAX_OVERRIDES)
        diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_TooManyOverrides));

    Service *service_out = &g_smSrv[1+g_smSmOverridesNum].cmif;
    serviceCreate(service_out, handle);
    service_out->own_handle = false;

    g_smSmOverridesNum++;
}

NX_GENERATE_SERVICE_GUARD(sm);

static Result _smCmifCmdInPid(u32 cmd_id) {
    u64 pid_placeholder = 0;
    return serviceDispatchIn(&g_smSrv[0].cmif, cmd_id, pid_placeholder, .in_send_pid = true);
}

static Result _smTipcCmdInPid(u32 cmd_id) {
    return tipcDispatch(&g_smSrv[0].tipc, cmd_id, .in_send_pid = true);
}

Result _smInitialize(void) {
    Handle sm_handle;
    Result rc = svcConnectToNamedPort(&sm_handle, "sm:");
    while (R_VALUE(rc) == KERNELRESULT(NotFound)) {
        svcSleepThread(50000000ul);
        rc = svcConnectToNamedPort(&sm_handle, "sm:");
    }

    // Call RegisterClient. This is unconditionally done through cmif,
    // see comment in smGetServiceOriginal for more details.
    if (R_SUCCEEDED(rc)) {
        serviceCreate(&g_smSrv[0].cmif, sm_handle);
        rc = _smCmifCmdInPid(0); // RegisterClient
    }

    return rc;
}

void _smCleanup(void) {
    serviceClose(&g_smSrv[0].cmif);
}

Service *smGetServiceSession(void) {
    return &g_smSrv[0].cmif;
}

TipcService *smGetServiceSessionTipc(void) {
    return &g_smSrv[0].tipc;
}

Result smGetServiceWrapper(Service* service_out, SmServiceName name) {
    Handle handle = smGetServiceOverride(name);
    bool own_handle = false;
    Result rc = 0;

    if (handle == INVALID_HANDLE) {
        own_handle = true;
        rc = smGetServiceOriginal(&handle, name);
    }

    if (R_SUCCEEDED(rc)) {
        serviceCreate(service_out, handle);
        service_out->own_handle = own_handle;
    }

    return rc;
}

Result smGetServiceOriginal(Handle* handle_out, SmServiceName name) {
    Result rc=0;
    // Even though GetServiceHandle is also available through tipc, we choose to only
    // call this command through cmif, since that is available on all system versions.
    for (size_t i=0; i<g_smSmOverridesNum+1; i++) {
        rc = serviceDispatchIn(&g_smSrv[i].cmif, 1, name,
            .out_handle_attrs = { SfOutHandleAttr_HipcMove },
            .out_handles = handle_out,
        );
        if (rc != MAKERESULT(Module_Sm, SmError_NotAllowed)) break;
    }
    return rc;
}

Result smRegisterService(Handle* handle_out, SmServiceSpaceSet service_space_set, SmServiceName name, bool is_light, s32 max_sessions) {
    if (_smShouldUseTipc())
        return smRegisterServiceTipc(handle_out, service_space_set, name, is_light, max_sessions);
    else
        return smRegisterServiceCmif(handle_out, name, is_light, max_sessions);
}

Result smRegisterServiceCmif(Handle* handle_out, SmServiceName name, bool is_light, s32 max_sessions) {
    Result rc=0;

    const struct {
        SmServiceName service_name;
        u8 is_light;
        s32 max_sessions;
    } in = { name, is_light!=0, max_sessions };

    for (size_t i=0; i<g_smSmOverridesNum+1; i++) {
        rc = serviceDispatchIn(&g_smSrv[i].cmif, 2, in,
            .out_handle_attrs = { SfOutHandleAttr_HipcMove },
            .out_handles = handle_out,
        );
        if (rc != MAKERESULT(Module_Sm, SmError_NotAllowed)) break;
    }
    return rc;
}

static Result _smRegisterServiceTipc(TipcService* s, Handle* handle_out, SmServiceSpaceSet service_space_set, SmServiceName name, bool is_light, s32 max_sessions) {
    #ifdef __SWITCH2__
    if (hosversionAtLeast(20,0,0)) {
        const struct {
            u32 service_space_set; // [S2] [20.0.0+]
            SmServiceName service_name;
            s32 max_sessions;
            u8 is_light;
        } in = { service_space_set, name, max_sessions, is_light!=0 };

        return tipcDispatchIn(s, 2, in,
            .out_handle_attrs = { SfOutHandleAttr_HipcMove },
            .out_handles = handle_out,
        );
    }
    #endif

    const struct {
        SmServiceName service_name;
        s32 max_sessions;
        u8 is_light;
    } in = { name, max_sessions, is_light!=0 };

    return tipcDispatchIn(s, 2, in,
        .out_handle_attrs = { SfOutHandleAttr_HipcMove },
        .out_handles = handle_out,
    );
}

Result smRegisterServiceTipc(Handle* handle_out, SmServiceSpaceSet service_space_set, SmServiceName name, bool is_light, s32 max_sessions) {
    Result rc=0;
    for (size_t i=0; i<g_smSmOverridesNum+1; i++) {
        rc = _smRegisterServiceTipc(&g_smSrv[i].tipc, handle_out, service_space_set, name, is_light, max_sessions);
        if (rc != MAKERESULT(Module_Sm, SmError_NotAllowed)) break;
    }
    return rc;
}

Result smUnregisterService(SmServiceSpaceSet service_space_set, SmServiceName name) {
    if (_smShouldUseTipc())
        return smUnregisterServiceTipc(service_space_set, name);
    else
        return smUnregisterServiceCmif(name);
}

Result smUnregisterServiceCmif(SmServiceName name) {
    Result rc=0;
    for (size_t i=0; i<g_smSmOverridesNum+1; i++) {
        rc = serviceDispatchIn(&g_smSrv[i].cmif, 3, name);
        if (rc != MAKERESULT(Module_Sm, SmError_NotAllowed)) break;
    }
    return rc;
}

static Result _smUnregisterServiceTipc(TipcService* s, SmServiceSpaceSet service_space_set, SmServiceName name) {
    #ifdef __SWITCH2__
    if (hosversionAtLeast(20,0,0)) {
        const struct {
            u32 service_space_set; // [S2] [20.0.0+]
            SmServiceName service_name;
        } in = { service_space_set, name };

        return tipcDispatchIn(s, 3, in);
    }
    #endif

    return tipcDispatchIn(s, 3, name);
}

Result smUnregisterServiceTipc(SmServiceSpaceSet service_space_set, SmServiceName name) {
    Result rc=0;
    for (size_t i=0; i<g_smSmOverridesNum+1; i++) {
        rc = _smUnregisterServiceTipc(&g_smSrv[i].tipc, service_space_set, name);
        if (rc != MAKERESULT(Module_Sm, SmError_NotAllowed)) break;
    }
    return rc;
}

Result smDetachClient(void) {
    if (hosversionIsAtmosphere())
        return smDetachClientTipc();
    else if (hosversionBetween(11, 12))
        return smDetachClientCmif();
    else
        return MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer);
}

Result smDetachClientCmif(void) {
    return _smCmifCmdInPid(4);
}

Result smDetachClientTipc(void) {
    return _smTipcCmdInPid(4);
}
