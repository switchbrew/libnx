/**
 * @file nro.h
 * @brief NRO/NRR headers.
 * @copyright libnx Authors
 */

#pragma once

#define NRRHEADER_MAGIC 0x3052524E

#define NROHEADER_MAGIC 0x304F524E

#define NROASSETHEADER_MAGIC 0x54455341
#define NROASSETHEADER_VERSION 0

typedef struct {
    u32 signature; // magicnum
    u8 sign_key_generation;
    u8 reserved_x5[0xB];
} NrrHeaderStart;

typedef struct {
    u64 program_id;
    u32 size;
    u8 nrr_kind;
    u8 reserved[0x3];
    u32 hash_list_offset_address;
    u32 num_hash;
    u8 reserved2[0x8];
    u8 nro_hash_list[];
} NrrHeaderEnd;

typedef struct {
    u64 program_id_mask;
    u64 program_id_pattern;
    u8 reserved[0x10];
} NrrCertificationStart;

/// NrrCertification for Nx.
typedef struct {
    NrrCertificationStart cert_start;
    u8 public_key[0x100];
    u8 sign[0x100];
} NrrCertificationNx;

/// NrrHeader for Nx.
typedef struct {
    NrrHeaderStart header_start;
    NrrCertificationNx certification;
    u8 sign[0x100];
    NrrHeaderEnd header_end;
} NrrHeaderNx;

/// Entry for each segment in the codebin.
typedef struct {
    u32 file_off;
    u32 size;
} NroSegment;

/// Offset 0x0 in the NRO.
typedef struct {
    u32 unused;
    u32 mod_offset;
    u8  padding[8];
} NroStart;

/// This follows NroStart, the actual nro-header.
typedef struct {
    u32 magic;
    u32 unk1;
    u32 size;
    u32 unk2;
    NroSegment segments[3];
    u32 bss_size;
    u32 unk3;
    u8  build_id[0x20];
    u8  padding[0x20];
} NroHeader;

/// Custom asset section.
typedef struct {
    u64 offset;
    u64 size;
} NroAssetSection;

/// Custom asset header.
typedef struct {
    u32 magic;
    u32 version;
    NroAssetSection icon;
    NroAssetSection nacp;
    NroAssetSection romfs;
} NroAssetHeader;

