/**
 * @file audu.h
 * @brief This is intended to be used internally by other aud* services. This was added with [S2].
 * @author yellows8
 * @copyright libnx Authors
 */

#pragma once

#ifdef __SWITCH2__

#include "../types.h"
#include "../sf/service.h"

Result auduGetAudioInManager(Service* srv_out);
Result auduGetAudioOutManager(Service* srv_out);
Result auduGetAudioRendererManager(Service* srv_out);
Result auduGetSpatialDownmixOutputModeManager(Service* srv_out);
Result auduGetKaraokeService(Service* srv_out); ///< [21.0.0+]

#endif
