/*
 * Region configuration for Mainland China.
 *
 * The core selects one region directory at build time through the include path
 * (-I config/regions/cn).  Keeping the civil timezone, default city, lunar
 * table and holiday rules here makes the region-specific inputs explicit; the
 * renderer and focus statistics consume the constants below instead of their
 * own numeric timezone copies.
 */
#ifndef KINDLE_DESK_REGION_CN_H
#define KINDLE_DESK_REGION_CN_H
#define KD_REGION_ID "cn"
#define KD_REGION_NAME "Mainland China"
#define KD_REGION_TZ_OFFSET_SECONDS 28800
#define KD_REGION_WEATHER_TZ_ENC "Asia%2FShanghai"
#define KD_REGION_DEFAULT_CITY 0

/* Source provenance is tracked in PROVENANCE.md; the lunar table is not yet
 * independently licensed for public redistribution. */
#include "lunar.h"
#endif
