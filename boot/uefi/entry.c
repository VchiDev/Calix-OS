#include "uefi/uefi.h"
#include "calix/boot_info.h"

EFI_GUID gEfiGraphicsOutputProtocolGuid = {
    0x9042a9de, 0x23dc, 0x4a38,
    {0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a}
};
EFI_GUID gEfiAcpi20TableGuid = {
    0x8868e871, 0xe4f1, 0x11d3,
    {0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}
};
EFI_GUID gEfiAcpi10TableGuid = {
    0xeb9d2d30, 0x2d88, 0x11d3,
    {0x9a, 0x16, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d}
};

static const CHAR16 kStarting[] = {
    'C','a','l','i','x',' ','U','E','F','I',' ','b','o','o','t','s','t','r','a','p',
    ' ','s','t','a','r','t','i','n','g','.', '\r', '\n', 0
};
static const CHAR16 kMemoryError[] = {
    'C','a','l','i','x',':',' ','U','E','F','I',' ','m','e','m','o','r','y',' ','m','a','p',
    ' ','f','a','i','l','e','d','.', '\r', '\n', 0
};
static const CHAR16 kBootInfoError[] = {
    'C','a','l','i','x',':',' ','c','o','u','l','d',' ','n','o','t',' ','a','l','l','o','c','a','t','e',
    ' ','b','o','o','t',' ','i','n','f','o','.', '\r', '\n', 0
};

static void print(EFI_SYSTEM_TABLE* system_table, const CHAR16* text) {
    if (system_table && system_table->ConOut && system_table->ConOut->OutputString)
        system_table->ConOut->OutputString(system_table->ConOut, text);
}

static int guid_equal(const EFI_GUID* a, const EFI_GUID* b) {
    const uint8_t* x = (const uint8_t*)a;
    const uint8_t* y = (const uint8_t*)b;
    for (unsigned i = 0; i < sizeof(EFI_GUID); ++i)
        if (x[i] != y[i]) return 0;
    return 1;
}

static void capture_platform_tables(EFI_SYSTEM_TABLE* system_table, CalixBootInfo* boot) {
    if (!system_table->ConfigurationTable) return;
    for (UINTN i = 0; i < system_table->NumberOfTableEntries; ++i) {
        EFI_CONFIGURATION_TABLE* entry = &system_table->ConfigurationTable[i];
        if (guid_equal(&entry->VendorGuid, &gEfiAcpi20TableGuid)) {
            boot->acpi_rsdp = (calix_u64)(uintptr_t)entry->VendorTable;
            return;
        }
        if (guid_equal(&entry->VendorGuid, &gEfiAcpi10TableGuid) && !boot->acpi_rsdp)
            boot->acpi_rsdp = (calix_u64)(uintptr_t)entry->VendorTable;
    }
}

static void capture_framebuffer(EFI_SYSTEM_TABLE* system_table, CalixBootInfo* boot) {
    EFI_GRAPHICS_OUTPUT_PROTOCOL* graphics = 0;
    EFI_STATUS status = system_table->BootServices->LocateProtocol(
        &gEfiGraphicsOutputProtocolGuid, 0, (void**)&graphics);
    if (EFI_ERROR(status) || !graphics || !graphics->Mode || !graphics->Mode->Info)
        return;

    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = graphics->Mode->Info;
    boot->framebuffer_base = graphics->Mode->FrameBufferBase;
    boot->framebuffer_size = graphics->Mode->FrameBufferSize;
    boot->framebuffer_width = info->HorizontalResolution;
    boot->framebuffer_height = info->VerticalResolution;
    boot->pixels_per_scanline = info->PixelsPerScanLine;
    boot->pixel_format = (calix_u32)info->PixelFormat;
    boot->red_mask = info->PixelInformation.RedMask;
    boot->green_mask = info->PixelInformation.GreenMask;
    boot->blue_mask = info->PixelInformation.BlueMask;
    boot->reserved_mask = info->PixelInformation.ReservedMask;
}

static EFI_STATUS acquire_memory_map(EFI_SYSTEM_TABLE* system_table,
                                     EFI_MEMORY_DESCRIPTOR** map,
                                     UINTN* map_size,
                                     UINTN* map_key,
                                     UINTN* descriptor_size,
                                     uint32_t* descriptor_version) {
    UINTN capacity = 64U * 1024U;
    EFI_STATUS status = system_table->BootServices->AllocatePool(
        EfiLoaderData, capacity, (void**)map);
    if (EFI_ERROR(status)) return status;

    for (;;) {
        *map_size = capacity;
        status = system_table->BootServices->GetMemoryMap(
            map_size, *map, map_key, descriptor_size, descriptor_version);
        if (status != EFI_BUFFER_TOO_SMALL) return status;

        /* Keep the old loader-data buffer reserved and retry with extra headroom. */
        capacity = (UINTN)(*map_size + (*map_size / 2U) + 8192U);
        status = system_table->BootServices->AllocatePool(
            EfiLoaderData, capacity, (void**)map);
        if (EFI_ERROR(status)) return status;
    }
}

EFI_STATUS efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE* system_table) {
    if (!system_table || !system_table->BootServices) return EFI_INVALID_PARAMETER;
    print(system_table, kStarting);

    CalixBootInfo* boot = 0;
    EFI_STATUS status = system_table->BootServices->AllocatePool(
        EfiLoaderData, sizeof(CalixBootInfo), (void**)&boot);
    if (EFI_ERROR(status) || !boot) {
        print(system_table, kBootInfoError);
        return status;
    }

    for (unsigned i = 0; i < sizeof(CalixBootInfo); ++i)
        ((uint8_t*)boot)[i] = 0;
    boot->magic = CALIX_BOOT_MAGIC;
    boot->version = CALIX_BOOT_VERSION;
    boot->structure_size = (calix_u32)sizeof(CalixBootInfo);
    boot->uefi_runtime_services = (calix_u64)(uintptr_t)system_table->RuntimeServices;

    capture_platform_tables(system_table, boot);
    capture_framebuffer(system_table, boot);

    EFI_MEMORY_DESCRIPTOR* memory_map = 0;
    UINTN memory_map_size = 0;
    UINTN map_key = 0;
    UINTN descriptor_size = 0;
    uint32_t descriptor_version = 0;

    status = acquire_memory_map(system_table, &memory_map, &memory_map_size,
                                &map_key, &descriptor_size, &descriptor_version);
    if (EFI_ERROR(status)) {
        print(system_table, kMemoryError);
        return status;
    }

    boot->memory_map = (calix_u64)(uintptr_t)memory_map;
    boot->memory_map_size = memory_map_size;
    boot->memory_descriptor_size = descriptor_size;
    boot->memory_descriptor_version = descriptor_version;

    /* A stale map key is retried with a fresh map, as required by UEFI. */
    int exited_boot_services = 0;
    for (unsigned attempt = 0; attempt < 8; ++attempt) {
        status = system_table->BootServices->ExitBootServices(image_handle, map_key);
        if (status == EFI_SUCCESS) { exited_boot_services = 1; break; }
        if (status != EFI_INVALID_PARAMETER) {
            for (;;) __asm__ volatile ("cli; hlt");
        }

        memory_map_size = 64U * 1024U;
        status = system_table->BootServices->GetMemoryMap(
            &memory_map_size, memory_map, &map_key, &descriptor_size, &descriptor_version);
        if (status == EFI_BUFFER_TOO_SMALL) {
            UINTN capacity = memory_map_size + (memory_map_size / 2U) + 8192U;
            EFI_MEMORY_DESCRIPTOR* replacement = 0;
            status = system_table->BootServices->AllocatePool(
                EfiLoaderData, capacity, (void**)&replacement);
            if (EFI_ERROR(status)) break;
            memory_map = replacement;
            memory_map_size = capacity;
            status = system_table->BootServices->GetMemoryMap(
                &memory_map_size, memory_map, &map_key, &descriptor_size, &descriptor_version);
        }
        if (EFI_ERROR(status)) break;
        boot->memory_map = (calix_u64)(uintptr_t)memory_map;
        boot->memory_map_size = memory_map_size;
        boot->memory_descriptor_size = descriptor_size;
        boot->memory_descriptor_version = descriptor_version;
    }

    if (!exited_boot_services) {
        /* Firmware boot services are no longer assumed to be usable here. */
        for (;;) __asm__ volatile ("cli; hlt");
    }

    extern void calix_kernel_main(CalixBootInfo* info);
    calix_kernel_main(boot);
    for (;;) __asm__ volatile ("cli; hlt");
}
