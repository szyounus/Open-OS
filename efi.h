// efi.h
// Minimal UEFI definitions (x86_64)
#ifndef EFI_H
#define EFI_H

#include <stdint.h>
#include <stddef.h>

// UEFI uses the Microsoft x64 calling convention.
#define EFIAPI __attribute__((ms_abi))

typedef uint64_t EFI_STATUS;
typedef void* EFI_HANDLE;
typedef uint16_t CHAR16;

#define EFI_SUCCESS          0ULL
#define EFI_BUFFER_TOO_SMALL 0x8000000000000005ULL

#define EFI_RESET_COLD       0
#define EFI_RESET_WARM       1
#define EFI_RESET_SHUTDOWN   2

typedef struct {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t  Data4[8];
} EFI_GUID;

// Graphics Output Protocol (GOP) GUID: {9042A9DE-23DC-4A38-96FB-7ADED080516A}
#define EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID \
    { 0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a } }

typedef struct {
    uint32_t Version;
    uint32_t HorizontalResolution;
    uint32_t VerticalResolution;
    uint32_t PixelFormat;
    uint32_t PixelInformation[4];
    uint32_t PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct {
    uint32_t MaxMode;
    uint32_t Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    uint64_t SizeOfInfo;
    uint64_t FrameBufferBase;
    uint64_t FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

typedef struct {
    void* QueryMode;
    void* SetMode;
    void* Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;

// Field ORDER and SIZE must match the UEFI spec exactly. Unused entries are
// void* placeholders so the offsets of the ones we call stay correct.
typedef struct {
    uint8_t  Header[24];
    void*    RaiseTPL;
    void*    RestoreTPL;
    void*    AllocatePages;
    void*    FreePages;
    EFI_STATUS (EFIAPI *GetMemoryMap)(
        uint64_t *MemoryMapSize,
        void     *MemoryMap,
        uint64_t *MapKey,
        uint64_t *DescriptorSize,
        uint32_t *DescriptorVersion
    );
    void*    AllocatePool;
    void*    FreePool;
    void*    CreateEvent;
    void*    SetTimer;
    void*    WaitForEvent;
    void*    SignalEvent;
    void*    CloseEvent;
    void*    CheckEvent;
    void*    InstallProtocolInterface;
    void*    ReinstallProtocolInterface;
    void*    UninstallProtocolInterface;
    void*    HandleProtocol;
    void*    Reserved;
    void*    RegisterProtocolNotify;
    void*    LocateHandle;
    void*    LocateDevicePath;
    void*    InstallConfigurationTable;
    void*    LoadImage;
    void*    StartImage;
    void*    Exit;
    void*    UnloadImage;
    EFI_STATUS (EFIAPI *ExitBootServices)(EFI_HANDLE ImageHandle, uint64_t MapKey);
    void*    GetNextMonotonicCount;
    void*    Stall;
    void*    SetWatchdogTimer;
    void*    ConnectController;
    void*    DisconnectController;
    void*    OpenProtocol;
    void*    CloseProtocol;
    void*    OpenProtocolInformation;
    void*    ProtocolsPerHandle;
    void*    LocateHandleBuffer;
    EFI_STATUS (EFIAPI *LocateProtocol)(
        EFI_GUID *Protocol,
        void     *Registration,
        void     **Interface
    );
} EFI_BOOT_SERVICES;

typedef struct {
    uint8_t  Header[24];
    void*    GetTime;
    void*    SetTime;
    void*    GetWakeupTime;
    void*    SetWakeupTime;
    void*    SetVirtualAddressMap;
    void*    ConvertPointer;
    void*    GetVariable;
    void*    GetNextVariableName;
    void*    SetVariable;
    void*    GetNextHighMonotonicCount;
    void (EFIAPI *ResetSystem)(
        int        ResetType,
        EFI_STATUS ResetStatus,
        uint64_t   DataSize,
        void      *ResetData
    );
} EFI_RUNTIME_SERVICES;

typedef struct {
    uint8_t               Header[24];
    CHAR16               *FirmwareVendor;
    uint32_t              FirmwareRevision;
    EFI_HANDLE            ConsoleInHandle;
    void*                 ConIn;
    EFI_HANDLE            ConsoleOutHandle;
    void*                 ConOut;
    EFI_HANDLE            StandardErrorHandle;
    void*                 StdErr;
    EFI_RUNTIME_SERVICES *RuntimeServices;
    EFI_BOOT_SERVICES    *BootServices;
} EFI_SYSTEM_TABLE;

#endif