#ifndef GENIUS_CORE_H
#define GENIUS_CORE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GENIUS_MAX_DRIVES 32
#define GENIUS_MAX_STR    128

typedef struct {
    int      index;                    /* Windows PhysicalDriveN, or sequential index on Linux */
    char     path[GENIUS_MAX_STR];     /* e.g. \\.\PhysicalDrive2 or /dev/sdb */
    char     model[GENIUS_MAX_STR];
    char     serial[GENIUS_MAX_STR];
    char     bus[32];                  /* SATA, NVMe, USB, Unknown */
    uint64_t size_bytes;
    uint32_t sector_size;
    int      is_read_only;
    int      is_os_disk;               /* 1 = protected boot/root disk */
    int      is_rom_mode;              /* 1 = suspicious tiny size or ROM model string */
    int      fault_code;               /* 0=OK, 1=ROM, 2=READONLY, 3=USB, 4=IO, 5=PARTITION */
    char     diagnosis[256];
} GeniusDriveInfo;

typedef void (*GeniusLogCallback)(const char *line, void *userdata);
typedef void (*GeniusProgressCallback)(int percent, const char *status, void *userdata);

/* Enumerate all attached block devices (safe read-only probe) */
int genius_enumerate_drives(GeniusDriveInfo *out_drives, int max_drives);

/* Run deep diagnosis on a single drive */
int genius_analyze_drive(GeniusDriveInfo *drive, GeniusLogCallback log_cb, void *userdata);

/* Adaptive repair loop: tries staged scripts & native ioctls until fixed or confirmed hardware fault */
int genius_auto_repair_drive(
    const GeniusDriveInfo *drive,
    const char *scripts_dir,
    int force_full_rewrite,
    GeniusLogCallback log_cb,
    GeniusProgressCallback prog_cb,
    void *userdata
);

/* Direct unbuffered raw rewrite (pattern: 0x00 or 0xFF) bypassing OS cache */
int genius_full_rewrite(
    const GeniusDriveInfo *drive,
    uint8_t pattern,
    int head_tail_only,
    uint64_t region_mb,
    GeniusLogCallback log_cb,
    GeniusProgressCallback prog_cb,
    void *userdata
);

/* Force clean + rebuild partition table (use_gpt: 1=GPT, 0=MBR) */
int genius_force_partition(
    const GeniusDriveInfo *drive,
    int use_gpt,
    GeniusLogCallback log_cb,
    void *userdata
);

#ifdef __cplusplus
}
#endif

#endif /* GENIUS_CORE_H */
