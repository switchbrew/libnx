/**
 * @file ts.h
 * @brief Temperature measurement (ts) service IPC wrapper.
 * @author yellows8
 * @copyright libnx Authors
 */
#pragma once
#include "../types.h"
#include "../sf/service.h"

/// Location
typedef enum {
    TsLocation_Internal = 0,    ///< TMP451 Internal: PCB
    TsLocation_External = 1,    ///< TMP451 External: SoC
} TsLocation;

typedef enum {
    TsDeviceCode_LocationInternal = 0x41000001u,
    TsDeviceCode_LocationExternal = 0x41000002u,
    #ifdef __SWITCH2__
    TsDeviceCode_CpuGroup  = 0x41000401u,
    TsDeviceCode_GpuGroup  = 0x41000402u,
    TsDeviceCode_Soc0Group = 0x41000403u,
    TsDeviceCode_Soc1Group = 0x41000404u,

    TsDeviceCode_CpuBjt0   = 0x4100040bu,
    TsDeviceCode_CpuBjt1   = 0x4100040cu,
    TsDeviceCode_CpuBjt2   = 0x4100040du,
    TsDeviceCode_CpuBjt3   = 0x4100040eu,
    TsDeviceCode_CpuBjt4   = 0x4100040fu,

    TsDeviceCode_GpuBjt0   = 0x41000410u,
    TsDeviceCode_GpuBjt1   = 0x41000411u,
    TsDeviceCode_GpuBjt2   = 0x41000412u,
    TsDeviceCode_GpuBjt3   = 0x41000413u,
    TsDeviceCode_GpuBjt4   = 0x41000414u,
    TsDeviceCode_GpuBjt5   = 0x41000415u,
    TsDeviceCode_GpuBjt6   = 0x41000416u,

    TsDeviceCode_Soc0Bjt0  = 0x41000417u,
    TsDeviceCode_Soc0Bjt1  = 0x41000418u,
    TsDeviceCode_Soc0Bjt2  = 0x41000419u,
    TsDeviceCode_Soc0Bjt3  = 0x4100041au,
    TsDeviceCode_Soc0Bjt4  = 0x4100041bu,
    TsDeviceCode_Soc0Bjt5  = 0x4100041cu,
    TsDeviceCode_Soc0Bjt6  = 0x4100041du,
    TsDeviceCode_Soc0Bjt7  = 0x4100041eu,

    TsDeviceCode_Soc1Bjt0  = 0x4100041fu,
    TsDeviceCode_Soc1Bjt1  = 0x41000420u,
    TsDeviceCode_Soc1Bjt2  = 0x41000421u,
    TsDeviceCode_Soc1Bjt3  = 0x41000422u,
    #endif
} TsDeviceCode;

typedef struct {
    Service s;
} TsSession;

/// Initialize ts.
Result tsInitialize(void);

/// Exit ts.
void tsExit(void);

/// Gets the Service for ts.
Service* tsGetServiceSession(void);

/**
 * @brief Gets the min/max temperature for the specified \ref TsLocation.
 * @param[in] location \ref TsLocation
 * @param[out] min_temperature Output minimum temperature in Celsius.
 * @param[out] max_temperature Output maximum temperature in Celsius.
 */
Result tsGetTemperatureRange(TsLocation location, s32 *min_temperature, s32 *max_temperature);

/**
 * @brief Gets the temperature for the specified \ref TsLocation.
 * @param[in] location \ref TsLocation
 * @param[out] temperature Output temperature in Celsius.
 */
Result tsGetTemperature(TsLocation location, s32 *temperature);

/**
 * @brief Gets the temperature for the specified \ref TsLocation, in MilliC. [1.0.0-13.2.1]
 * @param[in] location \ref TsLocation
 * @param[out] temperature Output temperature in MilliC.
 */
Result tsGetTemperatureMilliC(TsLocation location, s32 *temperature);

Result tsOpenSession(TsSession *s, TsDeviceCode device_code); ///< [8.0.0+]

Result tsSessionGetTemperature(TsSession *s, float *temperature); ///< [10.0.0+]
void tsSessionClose(TsSession *s);