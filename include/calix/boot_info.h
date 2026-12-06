#ifndef CALIX_BOOT_INFO_H
#define CALIX_BOOT_INFO_H

#include "calix/types.h"

#define CALIX_BOOT_MAGIC 0x43414C4958424F4FULL /* "CALIXBOO" */
#define CALIX_BOOT_VERSION 1U

typedef struct CalixMemoryDescriptor {
    calix_u32 type;
    calix_u32 padding;
    calix_u64 physical_start;
    calix_u64 virtual_start;
    calix_u64 number_of_pages;
    calix_u64 attributes;
} CalixMemoryDescriptor;

typedef struct CalixBootInfo {
    calix_u64 magic;
    calix_u32 version;
    calix_u32 structure_size;

    calix_u64 memory_map;
    calix_u64 memory_map_size;
    calix_u64 memory_descriptor_size;
    calix_u32 memory_descriptor_version;
    calix_u32 reserved0;

    calix_u64 framebuffer_base;
    calix_u64 framebuffer_size;
    calix_u32 framebuffer_width;
    calix_u32 framebuffer_height;
    calix_u32 pixels_per_scanline;
    calix_u32 pixel_format;
    calix_u32 red_mask;
    calix_u32 green_mask;
    calix_u32 blue_mask;
    calix_u32 reserved_mask;

    calix_u64 acpi_rsdp;
    calix_u64 uefi_runtime_services;
} CalixBootInfo;

#endif
