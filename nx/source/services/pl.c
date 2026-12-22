#define NX_SERVICE_ASSUME_NON_DOMAIN
#include "service_guard.h"
#include <string.h>
#include "kernel/shmem.h"
#include "runtime/hosversion.h"
#include "services/pl.h"

#define SHAREDMEMFONT_SIZE 0x1100000

static PlServiceType g_plServiceType;
static Service g_plSrv;
static SharedMemory g_plSharedmem;
static u32 g_plSharedmemSize;

static Result _plGetSharedMemoryNativeHandle(Handle* handle_out, u32 *size);

NX_GENERATE_SERVICE_GUARD_PARAMS(pl, (PlServiceType service_type), (service_type));

Result _plInitialize(PlServiceType service_type) {
    Result rc = MAKERESULT(Module_Libnx, LibnxError_BadInput);
    Handle sharedmem_handle=0;

    g_plServiceType = service_type;
    switch (g_plServiceType) {
        case PlServiceType_User:
            rc = smGetService(&g_plSrv, "pl:u");
            break;
        case PlServiceType_System:
            rc = smGetService(&g_plSrv, "pl:s");
            break;
    }

    if (R_SUCCEEDED(rc) && !(hosversionAtLeast(16,0,0) && g_plServiceType == PlServiceType_System)) {
        rc = _plGetSharedMemoryNativeHandle(&sharedmem_handle, &g_plSharedmemSize);

        if (R_SUCCEEDED(rc)) {
            shmemLoadRemote(&g_plSharedmem, sharedmem_handle, g_plSharedmemSize, Perm_R);

            rc = shmemMap(&g_plSharedmem);
        }
    }

    return rc;
}

void _plCleanup(void) {
    serviceClose(&g_plSrv);
    if (!(hosversionAtLeast(16,0,0) && g_plServiceType == PlServiceType_System))
        shmemClose(&g_plSharedmem);
}

Service* plGetServiceSession(void) {
    return &g_plSrv;
}

void* plGetSharedmemAddr(void) {
    return shmemGetAddr(&g_plSharedmem);
}

#ifndef __SWITCH2__
static Result _plCmdInU32NoOut(Service* srv, u32 inval, u32 cmd_id) {
    return serviceDispatchIn(srv, cmd_id, inval);
}

static Result _plCmdInU32OutU32(Service* srv, u32 inval, u32 *out, u32 cmd_id) {
    return serviceDispatchInOut(srv, cmd_id, inval, *out);
}

static Result _plRequestLoad(u32 SharedFontType) {
    if (hosversionAtLeast(16,0,0) && g_plServiceType == PlServiceType_System)
        return MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer);

    return _plCmdInU32NoOut(&g_plSrv, SharedFontType, 0);
}

static Result _plGetLoadState(u32 SharedFontType, u32* LoadState) {
    if (hosversionAtLeast(16,0,0) && g_plServiceType == PlServiceType_System)
        return MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer);

    return _plCmdInU32OutU32(&g_plSrv, SharedFontType, LoadState, 1);
}

static Result _plGetSize(u32 SharedFontType, u32* size) {
    if (hosversionAtLeast(16,0,0) && g_plServiceType == PlServiceType_System)
        return MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer);

    return _plCmdInU32OutU32(&g_plSrv, SharedFontType, size, 2);
}

static Result _plGetSharedMemoryAddressOffset(u32 SharedFontType, u32* offset) {
    if (hosversionAtLeast(16,0,0) && g_plServiceType == PlServiceType_System)
        return MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer);

    return _plCmdInU32OutU32(&g_plSrv, SharedFontType, offset, 3);
}
#endif

static Result _plGetSharedMemoryNativeHandle(Handle* handle_out, u32 *size) {
    if (hosversionAtLeast(16,0,0) && g_plServiceType == PlServiceType_System)
        return MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer);

    #ifndef __SWITCH2__
    *size = SHAREDMEMFONT_SIZE;
    return serviceDispatch(&g_plSrv, 4,
        .out_handle_attrs = { SfOutHandleAttr_HipcCopy },
        .out_handles = handle_out,
    );
    #else
    return serviceDispatchOut(&g_plSrv, 2000, *size,
        .out_handle_attrs = { SfOutHandleAttr_HipcCopy },
        .out_handles = handle_out,
    );
    #endif
}

#ifdef __SWITCH2__
static Result _plGetBuiltInFontData(u8 type, bool flag, bool *load_state, PlBuiltInFontData *data) {
    const struct {
        u8 type;
        u8 flag;
    } in = { type, flag!=0 };

    struct {
        u8 load_state;
        u8 pad[3];
        PlBuiltInFontData data;
    } out;

    Result rc = serviceDispatchInOut(&g_plSrv, 2010, in, out);
    if (R_SUCCEEDED(rc)) {
        if (load_state) *load_state = out.load_state & 1;
        if (data) *data = out.data;
    }
    return rc;
}

static Result _plGetBuiltInFontDataSet(u64 LanguageCode, bool flag, bool *load_state, const u8 *types, PlBuiltInFontData *data, s32 count, s32 *total_out) {
    const struct {
        u64 LanguageCode;
        u8 flag;
    } in = { LanguageCode, flag!=0 };

    struct {
        u8 load_state;
        u8 pad[3];
        s32 total_out;
    } out;

    Result rc = serviceDispatchInOut(&g_plSrv, 2020, in, out,
        .buffer_attrs = {
            SfBufferAttr_HipcMapAlias | SfBufferAttr_Out,
            SfBufferAttr_HipcMapAlias | SfBufferAttr_In,
        },
        .buffers = {
            { data, count*sizeof(PlBuiltInFontData) },
            { types, count },
        },
    );
    if (R_SUCCEEDED(rc)) {
        if (load_state) *load_state = out.load_state & 1;
        if (total_out) *total_out = out.total_out;
    }
    return rc;
}
#endif

static Result _plVerifyFontRange(u32 offset, u32 size) {
    if (offset >= g_plSharedmemSize || size > g_plSharedmemSize || ((u64)offset + (u64)size) > g_plSharedmemSize)
        return MAKERESULT(Module_Libnx, LibnxError_BadInput);

    return 0;
}

static Result _plRequestLoadWait(u32 SharedFontType) {
    Result rc=0;
    #ifndef __SWITCH2__
    u32 LoadState=0;
    #else
    bool LoadState=0;
    #endif
    bool load_started = 0;

    while(1) {//Wait/request for the font to be loaded if it's not already loaded.
        if (load_started) svcSleepThread(1000000000ULL / 60);

        #ifndef __SWITCH2__
        rc = _plGetLoadState(SharedFontType, &LoadState);
        if (R_FAILED(rc) || LoadState==0x1) break;
        #else
        rc = _plGetBuiltInFontData(SharedFontType, false, &LoadState, NULL);
        if (R_FAILED(rc) || LoadState) break;
        #endif

        if (load_started) continue;
        load_started = 1;
        #ifndef __SWITCH2__
        rc = _plRequestLoad(SharedFontType);
        if (R_FAILED(rc)) break;
        #endif
    }

    return rc;
}

Result plGetSharedFontByType(PlFontData* font, PlSharedFontType SharedFontType) {
    Result rc=0;
    u8* sharedmem_addr = (u8*)plGetSharedmemAddr();

    memset(font, 0, sizeof(PlFontData));

    #ifndef __SWITCH2__
    font->type = SharedFontType;

    rc = _plRequestLoadWait(SharedFontType);
    if (R_FAILED(rc)) return rc;

    rc = _plGetSize(SharedFontType, &font->size);
    if (R_FAILED(rc)) return rc;

    rc = _plGetSharedMemoryAddressOffset(SharedFontType, &font->offset);
    if (R_FAILED(rc)) return rc;

    rc = _plVerifyFontRange(font->offset, font->size);
    if (R_FAILED(rc)) return rc;

    font->address = &sharedmem_addr[font->offset];
    #else
    rc = _plRequestLoadWait(SharedFontType);
    if (R_FAILED(rc)) return rc;

    bool load_state=0;
    PlBuiltInFontData tmp_data={};
    rc = _plGetBuiltInFontData(SharedFontType, false, &load_state, &tmp_data);

    if (R_SUCCEEDED(rc)) {
        if (load_state) { // Should always be true since we used _plRequestLoadWait() above.
            font->type = tmp_data.type;
            font->offset = tmp_data.offset;
            font->size = tmp_data.size;
            font->address = &sharedmem_addr[font->offset];

            rc = _plVerifyFontRange(font->offset, font->size);
        }
    }
    #endif

    return rc;
}

Result plGetSharedFont(u64 LanguageCode, PlFontData* fonts, s32 max_fonts, s32* total_fonts) {
    if (hosversionAtLeast(16,0,0) && g_plServiceType == PlServiceType_System)
        return MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer);

    Result rc=0;

    u8* sharedmem_addr = (u8*)plGetSharedmemAddr();

    memset(fonts, 0, sizeof(PlFontData) * max_fonts);

    if (total_fonts) *total_fonts = 0;

    for (s32 i=0; i<PlSharedFontType_Total; i++) {
        rc = _plRequestLoadWait(i);
        if (R_FAILED(rc)) return rc;
    }

    #ifndef __SWITCH2__
    u32 types[PlSharedFontType_Total]={0};
    u32 offsets[PlSharedFontType_Total]={0};
    u32 sizes[PlSharedFontType_Total]={0};
    size_t size = PlSharedFontType_Total*sizeof(u32);
    s32 font_count=0;

    struct {
        u8 fonts_loaded;
        s32 total_fonts;
    } out;

    rc = serviceDispatchInOut(&g_plSrv, 5, LanguageCode, out,
        .buffer_attrs = {
            SfBufferAttr_HipcMapAlias | SfBufferAttr_Out,
            SfBufferAttr_HipcMapAlias | SfBufferAttr_Out,
            SfBufferAttr_HipcMapAlias | SfBufferAttr_Out,
        },
        .buffers = {
            { types, size },
            { offsets, size },
            { sizes, size },
        },
    );
    if (R_SUCCEEDED(rc) && out.fonts_loaded) {
        font_count = out.total_fonts;
        if (font_count > PlSharedFontType_Total) font_count = PlSharedFontType_Total;
        if (font_count > max_fonts) font_count = max_fonts;
        if (font_count < 0) font_count = 0;
        if (total_fonts) *total_fonts = font_count;
        if (font_count==0) return rc;

        for (s32 i=0; i<font_count; i++) {
            rc = _plVerifyFontRange(offsets[i], sizes[i]);
            if (R_FAILED(rc)) return rc;

            fonts[i].type = types[i];
            fonts[i].offset = offsets[i];
            fonts[i].size = sizes[i];

            fonts[i].address = &sharedmem_addr[offsets[i]];
        }
    }
    #else
    bool load_state=0;
    s32 total_out=0;

    u8 in_types[PlSharedFontType_Total]= {
        PlSharedFontType_Standard,
        PlSharedFontType_ChineseSimplified,
        PlSharedFontType_ExtChineseSimplified,
        PlSharedFontType_ChineseTraditional,
        PlSharedFontType_KO,
        PlSharedFontType_NintendoExt,
    };

    PlBuiltInFontData out_data[PlSharedFontType_Total]={};

    s32 count = max_fonts < PlSharedFontType_Total ? max_fonts : PlSharedFontType_Total;
    rc = _plGetBuiltInFontDataSet(LanguageCode, false, &load_state, in_types, out_data, count, &total_out);
    if (R_SUCCEEDED(rc) && load_state) {
        if (total_out > PlSharedFontType_Total) total_out = PlSharedFontType_Total;
        if (total_out > max_fonts) total_out = max_fonts;
        if (total_out < 0) total_out = 0;
        if (total_fonts) *total_fonts = total_out;

        for (s32 i=0; i<total_out; i++) {
            rc = _plVerifyFontRange(out_data[i].offset, out_data[i].size);
            if (R_FAILED(rc)) return rc;

            fonts[i].type = out_data[i].type;
            fonts[i].offset = out_data[i].offset;
            fonts[i].size = out_data[i].size;

            fonts[i].address = &sharedmem_addr[fonts[i].offset];
        }
    }
    #endif

    return rc;
}
