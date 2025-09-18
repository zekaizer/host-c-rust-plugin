/**
 * Plugin Interface Contract
 * Version 1.0.0
 *
 * This header defines the contract between host and plugins
 * for the bare metal embedded plugin system.
 */

#ifndef PLUGIN_INTERFACE_H
#define PLUGIN_INTERFACE_H

#include <stdint.h>
#include <stddef.h>

/* Magic number for plugin identification */
#define PLUGIN_MAGIC 0x504C4746  /* "PLGF" */

/* Version encoding: 0xMMmmpppp (Major, minor, patch) */
#define PLUGIN_VERSION 0x01000000  /* v1.0.0 */

/* Size limits */
#define MAX_PLUGIN_SIZE  8192
#define MAX_EXPORTS      32
#define MAX_NAME_LENGTH  64
#define PLUGIN_SLOT_COUNT 4

/* Return codes */
#define PLUGIN_SUCCESS           0
#define PLUGIN_ERROR_INVALID    -1
#define PLUGIN_ERROR_UNSUPPORTED -2
#define PLUGIN_ERROR_INTERNAL   -3

/* Plugin states */
typedef enum {
    PLUGIN_STATE_EMPTY = 0,
    PLUGIN_STATE_LOADING = 1,
    PLUGIN_STATE_READY = 2,
    PLUGIN_STATE_ERROR = 3
} plugin_state_t;

/* Plugin header structure (32 bytes) */
typedef struct {
    uint32_t magic;      /* Must be PLUGIN_MAGIC */
    uint32_t version;    /* Interface version */
    uint32_t size;       /* Total plugin size including header */
    uint32_t entry;      /* Entry point offset from header */
    uint32_t exports;    /* Export table offset from header */
    uint32_t code_size;  /* Size of code section */
    uint32_t data_size;  /* Size of data section */
    uint32_t checksum;   /* CRC32 checksum of entire plugin */
} plugin_header_t;

/* Export entry */
typedef struct {
    uint32_t name_offset;  /* Offset to null-terminated string */
    uint32_t func_offset;  /* Offset to function */
} export_entry_t;

/* Export table */
typedef struct {
    uint32_t count;                    /* Number of exports */
    export_entry_t entries[];          /* Variable length array */
} export_table_t;

/* Host interface - services provided to plugins */
typedef struct {
    uint32_t version;                  /* Host interface version */
    void (*log)(const char* msg);      /* Logging function */
    uint32_t (*get_tick)(void);        /* Get system tick */
} host_interface_t;

/* Plugin interface - standard functions plugins must implement */
typedef struct {
    int32_t (*init)(const host_interface_t* host);
    int32_t (*execute)(uint32_t cmd, const uint8_t* input, uint8_t* output);
    int32_t (*shutdown)(void);
} plugin_interface_t;

/* Plugin registry entry */
typedef struct {
    uint8_t slot;                      /* Slot number (0-3) */
    plugin_state_t state;              /* Current state */
    uintptr_t base_addr;              /* Base address in memory */
    plugin_header_t header;            /* Cached header */
    export_table_t* exports;           /* Export table pointer */
} plugin_registry_t;

/* Host API functions */
int32_t plugin_load(const uint8_t* data, size_t size, uint8_t slot);
int32_t plugin_unload(uint8_t slot);
int32_t plugin_execute(uint8_t slot, uint32_t cmd, const uint8_t* input, uint8_t* output);
void* plugin_get_export(uint8_t slot, const char* name);
plugin_state_t plugin_get_state(uint8_t slot);

/* Validation functions */
int32_t plugin_validate_header(const plugin_header_t* header);
uint32_t plugin_calculate_checksum(const uint8_t* data, size_t size);

#endif /* PLUGIN_INTERFACE_H */