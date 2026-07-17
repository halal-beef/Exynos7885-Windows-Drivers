/*++

Copyright (c) Microsoft Corporation.  All rights reserved.
Copyright (c) 2025 N1kroks
Copyright (c) 2026 Aistop

    THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY
    KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A PARTICULAR
    PURPOSE.

Module Name:

    Driver.c

Environment:

    Kernel mode

--*/

#include "driver.h"
#include "driver.tmh"
#include <acpiioct.h>

#ifdef ALLOC_PRAGMA
#pragma alloc_text (INIT, DriverEntry)
#pragma alloc_text (PAGE, GPIOEvtDeviceAdd)
#pragma alloc_text (PAGE, GPIOEvtDriverContextCleanup)
#pragma alloc_text (PAGE, GPIOEvtDriverUnload)
#endif

#define Read32 READ_REGISTER_NOFENCE_ULONG
#define Write32 WRITE_REGISTER_NOFENCE_ULONG

//
// For reference with downstream device tree:
//
// -------------------------------------------------------------------
// |   GPIO controller name  | Bank ID | Bank | Pins    | Pins (hex) |
// |-------------------------|---------|------|---------|------------|
// |  EXYNOS7870_GPIO_ALIVE  |    0    | ETC0 | 0-7     | 0x0-0x7    |
// |  EXYNOS7870_GPIO_ALIVE  |    1    | ETC1 | 8-15    | 0x8-0xF    |
// |  EXYNOS7870_GPIO_ALIVE  |    2    | GPA0 | 16-23   | 0x10-0x17  |
// |  EXYNOS7870_GPIO_ALIVE  |    3    | GPA1 | 24-31   | 0x18-0x1F  |
// |  EXYNOS7870_GPIO_ALIVE  |    4    | GPA2 | 32-39   | 0x20-0x27  |
// |  EXYNOS7870_GPIO_ALIVE  |    5    | GPQ0 | 40-47   | 0x28-0x2F  |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_ESE   |    0    | GPC7 | 0-7     | 0x0-0x7    |
// |-------------------------|---------|------|---------|------------|
// | EXYNOS7870_GPIO_DISPAUD |    0    | GPZ0 | 0-7     | 0x0-0x7    |
// | EXYNOS7870_GPIO_DISPAUD |    1    | GPZ1 | 8-15    | 0x8-0xF    |
// | EXYNOS7870_GPIO_DISPAUD |    2    | GPZ2 | 16-23   | 0x10-0x17  |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_FSYS  |    0    | GPR0 | 0-7     | 0x8-0xF    |
// |   EXYNOS7870_GPIO_FSYS  |    1    | GPR1 | 8-15    | 0x10-0x17  |
// |   EXYNOS7870_GPIO_FSYS  |    2    | GPR2 | 16-23   | 0x18-0x1F  |
// |   EXYNOS7870_GPIO_FSYS  |    3    | GPR3 | 24-31   | 0x20-0x27  |
// |   EXYNOS7870_GPIO_FSYS  |    4    | GPR4 | 32-39   | 0x28-0x2F  |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_MIF   |    0    | GPM0 | 0-7     | 0x0-0x7    |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_NFC   |    0    | GPC2 | 0-7     | 0x0-0x7    |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_TOP   |    0    | GPB0 | 0-7     | 0x0-0x7    |
// |   EXYNOS7870_GPIO_TOP   |    1    | GPC0 | 8-15    | 0x8-0xF    |
// |   EXYNOS7870_GPIO_TOP   |    2    | GPC1 | 16-23   | 0x10-0x17  |
// |   EXYNOS7870_GPIO_TOP   |    3    | GPC4 | 24-31   | 0x18-0x1F  |
// |   EXYNOS7870_GPIO_TOP   |    4    | GPC5 | 32-39   | 0x20-0x27  |
// |   EXYNOS7870_GPIO_TOP   |    5    | GPC6 | 40-47   | 0x28-0x2F  |
// |   EXYNOS7870_GPIO_TOP   |    6    | GPC8 | 48-55   | 0x30-0x37  |
// |   EXYNOS7870_GPIO_TOP   |    7    | GPC9 | 56-63   | 0x38-0x3F  |
// |   EXYNOS7870_GPIO_TOP   |    8    | GPD1 | 64-71   | 0x40-0x47  |
// |   EXYNOS7870_GPIO_TOP   |    9    | GPD2 | 72-79   | 0x48-0x4F  |
// |   EXYNOS7870_GPIO_TOP   |   10    | GPD3 | 80-87   | 0x50-0x57  |
// |   EXYNOS7870_GPIO_TOP   |   11    | GPD4 | 88-95   | 0x58-0x5F  |
// |         RESERVED        |   12    | RSRV | 96-103  | 0x60-0x67  |  <-- There is no GPIO bank at offset 0x180, do not use
// |   EXYNOS7870_GPIO_TOP   |   13    | GPE0 | 104-111 | 0x68-0x6F  |
// |   EXYNOS7870_GPIO_TOP   |   14    | GPF0 | 112-119 | 0x70-0x77  |
// |   EXYNOS7870_GPIO_TOP   |   15    | GPF1 | 120-127 | 0x78-0x7F  |
// |   EXYNOS7870_GPIO_TOP   |   16    | GPF2 | 128-135 | 0x80-0x87  |
// |   EXYNOS7870_GPIO_TOP   |   17    | GPF3 | 136-143 | 0x88-0x8F  |
// |   EXYNOS7870_GPIO_TOP   |   18    | GPF4 | 144-151 | 0x90-0x97  |
// |-------------------------|---------|------|---------|------------|
// |  EXYNOS7870_GPIO_TOUCH  |    0    | GPC3 | 0-7     | 0x0-0x7    |
// -------------------------------------------------------------------

NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
    )
{
    WDFDRIVER Driver;
    WDF_DRIVER_CONFIG config;
    NTSTATUS status;
    WDF_OBJECT_ATTRIBUTES attributes;
    GPIO_CLIENT_REGISTRATION_PACKET registrationPacket;

    //
    // Initialize WPP Tracing
    //
    WPP_INIT_TRACING(DriverObject, RegistryPath);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.EvtCleanupCallback = GPIOEvtDriverContextCleanup;

    WDF_DRIVER_CONFIG_INIT(&config, GPIOEvtDeviceAdd);
    config.EvtDriverUnload = GPIOEvtDriverUnload;

    status = WdfDriverCreate(DriverObject,
                             RegistryPath,
                             WDF_NO_OBJECT_ATTRIBUTES,
                             &config,
                             &Driver
                             );

    if (!NT_SUCCESS(status)) {
        TraceEvents(TRACE_LEVEL_ERROR, TRACE_DRIVER, "WdfDriverCreate failed %!STATUS!", status);
        WPP_CLEANUP(DriverObject);
        return status;
    }

    RtlZeroMemory(&registrationPacket, sizeof(GPIO_CLIENT_REGISTRATION_PACKET));
    registrationPacket.Version = GPIO_CLIENT_VERSION;
    registrationPacket.Size = sizeof(GPIO_CLIENT_REGISTRATION_PACKET);

    registrationPacket.ControllerContextSize = sizeof(GPIO_DEVICE_CONTEXT);

    registrationPacket.CLIENT_PrepareController = GPIOPrepareController;
    registrationPacket.CLIENT_ReleaseController = GPIOReleaseController;

    registrationPacket.CLIENT_QueryControllerBasicInformation = GPIOQueryControllerBasicInformation;

    registrationPacket.CLIENT_StartController = GPIOStartController;
    registrationPacket.CLIENT_StopController = GPIOStopController;

    registrationPacket.CLIENT_ConnectIoPins = GPIOConnectIoPins;
    registrationPacket.CLIENT_DisconnectIoPins = GPIODisconnectIoPins;

    registrationPacket.CLIENT_ReadGpioPins = GPIOReadGpioPins;
    registrationPacket.CLIENT_WriteGpioPins = GPIOWriteGpioPins;

    registrationPacket.CLIENT_EnableInterrupt = GPIOEnableInterrupt;
    registrationPacket.CLIENT_DisableInterrupt = GPIODisableInterrupt;
    registrationPacket.CLIENT_ReconfigureInterrupt = GPIOReconfigureInterrupt;

    registrationPacket.CLIENT_MaskInterrupts = GPIOMaskInterrupts;
    registrationPacket.CLIENT_UnmaskInterrupt = GPIOUnmaskInterrupt;

    registrationPacket.CLIENT_QueryActiveInterrupts = GPIOQueryActiveInterrupts;
    registrationPacket.CLIENT_ClearActiveInterrupts = GPIOClearActiveInterrupts;

    registrationPacket.CLIENT_ConnectFunctionConfigPins = GPIOConnectFunctionConfigPins;
    registrationPacket.CLIENT_DisconnectFunctionConfigPins = GPIODisconnectFunctionConfigPins;

    status = GPIO_CLX_RegisterClient(Driver, &registrationPacket, RegistryPath);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);

    return status;
}

NTSTATUS
GPIOEvtDeviceAdd(
    _In_    WDFDRIVER       Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
    )
{
    NTSTATUS status;
    WDF_OBJECT_ATTRIBUTES deviceAttributes;
    WDFDEVICE device;

    UNREFERENCED_PARAMETER(Driver);

    PAGED_CODE();

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    status = GPIO_CLX_ProcessAddDevicePreDeviceCreate(Driver, DeviceInit, &deviceAttributes);
    if (!NT_SUCCESS(status))
        goto Exit;

    status = WdfDeviceCreate(&DeviceInit, &deviceAttributes, &device);
    if (!NT_SUCCESS(status))
        goto Exit;

    status = GPIO_CLX_ProcessAddDevicePostDeviceCreate(Driver, device);
    if (!NT_SUCCESS(status))
        goto Exit;

Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);
    return status;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIOPrepareController(
    _In_ WDFDEVICE Device,
    _In_ PVOID Context,
    _In_ WDFCMRESLIST ResourcesRaw,
    _In_ WDFCMRESLIST ResourcesTranslated
    )
{
    NTSTATUS status;
    PGPIO_DEVICE_CONTEXT gpioContext;
    PCM_PARTIAL_RESOURCE_DESCRIPTOR descriptor;
    ULONG resourceCount;
    ACPI_EVAL_INPUT_BUFFER gpioCountInfoBufferIn;
    UINT8 acpiOutputBuffer[sizeof(PACPI_EVAL_OUTPUT_BUFFER) + sizeof(ACPI_METHOD_ARGUMENT)];
    PACPI_EVAL_OUTPUT_BUFFER gpioCountInfoBufferOut;
    WDF_MEMORY_DESCRIPTOR gpioCountMemoryDescriptorIn;
    WDF_MEMORY_DESCRIPTOR gpioCountMemoryDescriptorOut;
    WDFIOTARGET ioTarget;

    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(ResourcesRaw);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    status = STATUS_INSUFFICIENT_RESOURCES;

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;

    ioTarget = WdfDeviceGetIoTarget(Device);

    gpioCountInfoBufferIn.Signature = ACPI_EVAL_INPUT_BUFFER_SIGNATURE;
    RtlCopyMemory(gpioCountInfoBufferIn.MethodName,
        GPIO_COUNT_ACPI_METHOD_NAME,
        sizeof(gpioCountInfoBufferIn.MethodName));
    WDF_MEMORY_DESCRIPTOR_INIT_BUFFER(&gpioCountMemoryDescriptorIn,
        (PVOID)&gpioCountInfoBufferIn,
        sizeof(ACPI_EVAL_INPUT_BUFFER));

    RtlZeroMemory(&acpiOutputBuffer, sizeof(acpiOutputBuffer));
    WDF_MEMORY_DESCRIPTOR_INIT_BUFFER(&gpioCountMemoryDescriptorOut,
        (PVOID)acpiOutputBuffer,
        sizeof(ACPI_EVAL_OUTPUT_BUFFER));

    status = WdfIoTargetSendIoctlSynchronously(ioTarget,
        NULL,
        IOCTL_ACPI_EVAL_METHOD,
        &gpioCountMemoryDescriptorIn,
        &gpioCountMemoryDescriptorOut,
        NULL,
        NULL);

    if (status != STATUS_SUCCESS) {
        TraceEvents(TRACE_LEVEL_ERROR, TRACE_DRIVER, "Failed to send IOCTL to get pin count! Status = %!STATUS!", status);
        goto Exit;
    }

    gpioCountInfoBufferOut = (PACPI_EVAL_OUTPUT_BUFFER)acpiOutputBuffer;

    if (gpioCountInfoBufferOut->Count == 1) {
        gpioContext->PinCount = (USHORT)gpioCountInfoBufferOut->Argument->Argument;
    }
    else {
        TraceEvents(TRACE_LEVEL_ERROR, TRACE_DRIVER, "Failed to get pin count from ACPI! Sig: 0x%X, Count: 0x%X, Arg->Type: 0x%X", gpioCountInfoBufferOut->Signature, gpioCountInfoBufferOut->Count, gpioCountInfoBufferOut->Argument->Type);
        status = STATUS_UNSUCCESSFUL;
        goto Exit;
    }

    resourceCount = WdfCmResourceListGetCount(ResourcesTranslated);
    for (ULONG Index = 0; Index < resourceCount; Index++) {
        descriptor = WdfCmResourceListGetDescriptor(ResourcesTranslated, Index);
        switch (descriptor->Type) {
        case CmResourceTypeMemory:
            if (gpioContext->Base == 0) {
                gpioContext->Base = (ULONG_PTR)MmMapIoSpaceEx(descriptor->u.Memory.Start, descriptor->u.Memory.Length, PAGE_NOCACHE | PAGE_READWRITE);
                gpioContext->Length = descriptor->u.Memory.Length;

                status = STATUS_SUCCESS;

                if (gpioContext->Base == 0) {
                    TraceEvents(TRACE_LEVEL_ERROR, TRACE_DRIVER, "MmMapIoSpaceEx failed!");
                    status = STATUS_UNSUCCESSFUL;
                }
            }
            break;
        default:
            break;
        }
        if (!NT_SUCCESS(status))
            goto Exit;
    }

Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);
    return status;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIOReleaseController(
    _In_ WDFDEVICE Device,
    _In_ PVOID Context
    )
{
    PGPIO_DEVICE_CONTEXT gpioContext;
    UNREFERENCED_PARAMETER(Device);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;
    if (gpioContext->Base != 0) {
        MmUnmapIoSpace((PULONG)gpioContext->Base, gpioContext->Length);
    }

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit");
    return STATUS_SUCCESS;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIOQueryControllerBasicInformation(
    _In_ PVOID Context,
    _Out_ PCLIENT_CONTROLLER_BASIC_INFORMATION ControllerInformation
    )
{
    PGPIO_DEVICE_CONTEXT gpioContext;

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;

    ControllerInformation->Version = GPIO_CONTROLLER_BASIC_INFORMATION_VERSION;
    ControllerInformation->Size = sizeof(CLIENT_CONTROLLER_BASIC_INFORMATION);


    if (gpioContext->PinCount % 8 != 0) {
        TraceEvents(TRACE_LEVEL_ERROR, TRACE_DRIVER, "The specified amount of total GPIO pins on the controller is less than the amount of GPIO pins per bank! Specified amount: %d", gpioContext->PinCount);
        return STATUS_UNSUCCESSFUL;
    }

    ControllerInformation->TotalPins = gpioContext->PinCount;

    // Set up 1 pin per bank for interrupt compatibility
    ControllerInformation->NumberOfPinsPerBank = FAKE_GPIO_PER_BANK;

    ControllerInformation->Flags.DeviceIdlePowerMgmtSupported = FALSE;
    ControllerInformation->Flags.BankIdlePowerMgmtSupported = FALSE;

    ControllerInformation->Flags.MemoryMappedController = TRUE;
    ControllerInformation->Flags.EmulateDebouncing = TRUE;

    return STATUS_SUCCESS;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIOStartController(
    _In_ PVOID Context,
    _In_ BOOLEAN RestoreContext,
    _In_ WDF_POWER_DEVICE_STATE PreviousPowerState
    )
{
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(RestoreContext);
    UNREFERENCED_PARAMETER(PreviousPowerState);

    return STATUS_SUCCESS;
}

_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIOStopController(
    _In_ PVOID Context,
    _In_ BOOLEAN SaveContext,
    _In_ WDF_POWER_DEVICE_STATE TargetState
)
{
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(SaveContext);
    UNREFERENCED_PARAMETER(TargetState);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOConfigurePinWithFunctionConfig(
    _In_ GPIO_DEVICE_CONTEXT* Context,
    _In_ BANK_ID bankId,
    _In_ PIN_NUMBER pinNumber,
    _In_ ULONG Function,
    _In_ UCHAR PullConfiguration
)
{
    NTSTATUS status;
    ULONG reg;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");
    status = STATUS_SUCCESS;

    reg = Read32((PULONG)(Context->Base + GPIO_PULL_REG(bankId)));

    switch (PullConfiguration) {
    case GPIO_PIN_PULL_CONFIGURATION_NONE:
        reg &= ~GPIO_PIN_PULL_MASK(pinNumber);
        reg |= GPIO_PIN_PULL(pinNumber, NO_PULL);
        break;
    case GPIO_PIN_PULL_CONFIGURATION_PULLDOWN:
        reg &= ~GPIO_PIN_PULL_MASK(pinNumber);
        reg |= GPIO_PIN_PULL(pinNumber, PULL_DOWN);
        break;
    case GPIO_PIN_PULL_CONFIGURATION_PULLUP:
        reg &= ~GPIO_PIN_PULL_MASK(pinNumber);
        reg |= GPIO_PIN_PULL(pinNumber, PULL_UP);
        break;
    case GPIO_PIN_PULL_CONFIGURATION_DEFAULT:
        break;
    default:
        status = STATUS_INVALID_PARAMETER;
        goto Exit;
        break;
    }

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: GPIO %d, bank %d, writing 0x%X to PULL (0x%llX)", pinNumber, bankId, reg, (ULONGLONG)(Context->Base + GPIO_CON_REG(bankId)));

    Write32((PULONG)(Context->Base + GPIO_PULL_REG(bankId)), reg);


    reg = Read32((PULONG)(Context->Base + GPIO_CON_REG(bankId)));

    if (Function <= 0xF) {
        reg &= ~GPIO_PIN_FUNC_MASK(pinNumber);
        reg |= GPIO_PIN_FUNC(pinNumber, Function);
    }
    else {
        TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: Invalid function specified! Value: 0x%X", Function);
        status = STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: GPIO %d, bank %d, writing 0x%X to CON (0x%llX)", pinNumber, bankId, reg, (ULONGLONG)(Context->Base + GPIO_CON_REG(bankId)));

    Write32((PULONG)(Context->Base + GPIO_CON_REG(bankId)), reg);

Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);
    return status;
}

NTSTATUS
GPIOConfigurePin(
    _In_ GPIO_DEVICE_CONTEXT* Context,
    _In_ BANK_ID bankId,
    _In_ PIN_NUMBER pinNumber,
    _In_ GPIO_CONNECT_IO_PINS_MODE ConnectMode,
    _In_ UCHAR PullConfiguration,
    _In_ USHORT DriveStrength
    )
{
    NTSTATUS status;
    ULONG reg;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");
    status = STATUS_SUCCESS;

    reg = Read32((PULONG)(Context->Base + GPIO_PULL_REG(bankId)));

    switch (PullConfiguration) {
    case GPIO_PIN_PULL_CONFIGURATION_NONE:
        reg &= ~GPIO_PIN_PULL_MASK(pinNumber);
        reg |= GPIO_PIN_PULL(pinNumber, NO_PULL);
        break;
    case GPIO_PIN_PULL_CONFIGURATION_PULLDOWN:
        reg &= ~GPIO_PIN_PULL_MASK(pinNumber);
        reg |= GPIO_PIN_PULL(pinNumber, PULL_DOWN);
        break;
    case GPIO_PIN_PULL_CONFIGURATION_PULLUP:
        reg &= ~GPIO_PIN_PULL_MASK(pinNumber);
        reg |= GPIO_PIN_PULL(pinNumber, PULL_UP);
        break;
    case GPIO_PIN_PULL_CONFIGURATION_DEFAULT:
        break;
    default:
        status = STATUS_INVALID_PARAMETER;
        goto Exit;
        break;
    }

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: GPIO %d, bank %d, writing 0x%X to PULL (0x%llX)", pinNumber, bankId, reg, (ULONGLONG)(Context->Base + GPIO_CON_REG(bankId)));

    Write32((PULONG)(Context->Base + GPIO_PULL_REG(bankId)), reg);


    reg = Read32((PULONG)(Context->Base + GPIO_DRV_REG(bankId)));

    switch (DriveStrength) {
    case GPIO_DRIVE_STRENGTH_200MA:
        reg &= ~GPIO_PIN_DRIVE_STRENGTH_MASK(pinNumber);
        reg |= GPIO_PIN_DRIVE_STRENGTH(pinNumber, GPIO_DRIVE_STRENGTH_1X);
        break;
    case GPIO_DRIVE_STRENGTH_400MA:
        reg &= ~GPIO_PIN_DRIVE_STRENGTH_MASK(pinNumber);
        reg |= GPIO_PIN_DRIVE_STRENGTH(pinNumber, GPIO_DRIVE_STRENGTH_2X);
        break;
    case GPIO_DRIVE_STRENGTH_600MA:
        reg &= ~GPIO_PIN_DRIVE_STRENGTH_MASK(pinNumber);
        reg |= GPIO_PIN_DRIVE_STRENGTH(pinNumber, GPIO_DRIVE_STRENGTH_3X);
        break;
    case GPIO_DRIVE_STRENGTH_800MA:
        reg &= ~GPIO_PIN_DRIVE_STRENGTH_MASK(pinNumber);
        reg |= GPIO_PIN_DRIVE_STRENGTH(pinNumber, GPIO_DRIVE_STRENGTH_4X);
        break;
    default:
        status = STATUS_INVALID_PARAMETER;
        goto Exit;
        break;
    }

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: GPIO %d, bank %d, writing 0x%X to DRV (0x%llX)", pinNumber, bankId, reg, (ULONGLONG)(Context->Base + GPIO_CON_REG(bankId)));

    Write32((PULONG)(Context->Base + GPIO_DRV_REG(bankId)), reg);


    reg = Read32((PULONG)(Context->Base + GPIO_CON_REG(bankId)));

    switch (ConnectMode) {
    case ConnectModeInput:
        reg &= ~GPIO_PIN_FUNC_MASK(pinNumber);
        reg |= GPIO_PIN_FUNC(pinNumber, INPUT);
        break;
    case ConnectModeOutput:
        reg &= ~GPIO_PIN_FUNC_MASK(pinNumber);
        reg |= GPIO_PIN_FUNC(pinNumber, OUTPUT);
        break;
    default:
        status = STATUS_INVALID_PARAMETER;
        goto Exit;
        break;
    }

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: GPIO %d, bank %d, writing 0x%X to CON (0x%llX)", pinNumber, bankId, reg, (ULONGLONG)(Context->Base + GPIO_CON_REG(bankId)));

    Write32((PULONG)(Context->Base + GPIO_CON_REG(bankId)), reg);

Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);
    return status;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIOConnectFunctionConfigPins(
    _In_ PVOID Context,
    _In_ PGPIO_CONNECT_FUNCTION_CONFIG_PINS_PARAMETERS ConnectParameters
)
{
    NTSTATUS status;
    PGPIO_DEVICE_CONTEXT gpioContext;
    PPIN_NUMBER pinNumberTable;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");
    status = STATUS_SUCCESS;

    PIN_NUMBER pinNumber = ConnectParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = ConnectParameters->BankId / GPIO_PER_BANK;

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;

    GPIOConfigurePinWithFunctionConfig(gpioContext, pinNumber, bankId, ConnectParameters->FunctionNumber, ConnectParameters->PullConfiguration);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "GPIO[%d] bank %d mode: %d, pull: %d", pinNumber, bankId, ConnectParameters->FunctionNumber, ConnectParameters->PullConfiguration);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);
    return status;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIODisconnectFunctionConfigPins(
    _In_ PVOID Context,
    _In_ PGPIO_DISCONNECT_FUNCTION_CONFIG_PINS_PARAMETERS DisconnectParameters
)
{
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(DisconnectParameters);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit");
    return STATUS_SUCCESS;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIOConnectIoPins(
    _In_ PVOID Context,
    _In_ PGPIO_CONNECT_IO_PINS_PARAMETERS ConnectParameters
    )
{
    NTSTATUS status;
    PGPIO_DEVICE_CONTEXT gpioContext;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");
    status = STATUS_SUCCESS;

    PIN_NUMBER pinNumber = ConnectParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = ConnectParameters->BankId / GPIO_PER_BANK;

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;

    GPIOConfigurePin(gpioContext, pinNumber, bankId, ConnectParameters->ConnectMode, ConnectParameters->PullConfiguration, ConnectParameters->DriveStrength);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "GPIO[%d] bank %d mode: %d, pull: %d", pinNumber, bankId, ConnectParameters->ConnectMode, ConnectParameters->PullConfiguration);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);
    return status;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIODisconnectIoPins(
    _In_ PVOID Context,
    _In_ PGPIO_DISCONNECT_IO_PINS_PARAMETERS DisconnectParameters
    )
{
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(DisconnectParameters);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit");
    return STATUS_SUCCESS;
}

_Must_inspect_result_
NTSTATUS
GPIOReadGpioPins(
    _In_ PVOID Context,
    _In_ PGPIO_READ_PINS_PARAMETERS ReadParameters
)
{
    PGPIO_DEVICE_CONTEXT gpioContext;
    ULONG reg;
    RTL_BITMAP bitMap;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    PIN_NUMBER pinNumber = ReadParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = ReadParameters->BankId / GPIO_PER_BANK;

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;
    RtlInitializeBitMap(&bitMap, ReadParameters->Buffer, GPIO_PER_BANK);

    reg = Read32((PULONG)(gpioContext->Base + GPIO_DAT_REG(bankId)));

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: read 0x%X from DAT (0x%llX)", reg, (ULONGLONG)(gpioContext->Base + GPIO_DAT_REG(bankId)));

    if (reg & GPIO_PIN_HIGH_MASK(pinNumber))
        RtlSetBit(&bitMap, 0);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit");
    return STATUS_SUCCESS;
}

_Must_inspect_result_
NTSTATUS
GPIOWriteGpioPins(
    _In_ PVOID Context,
    _In_ PGPIO_WRITE_PINS_PARAMETERS WriteParameters
)
{
    PGPIO_DEVICE_CONTEXT gpioContext;
    ULONG reg;
    UINT32 gpioVal;
    RTL_BITMAP bitMap;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    PIN_NUMBER pinNumber = WriteParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = WriteParameters->BankId / GPIO_PER_BANK;

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;
    RtlInitializeBitMap(&bitMap, WriteParameters->Buffer, GPIO_PER_BANK);

    reg = Read32((PULONG)(gpioContext->Base + GPIO_DAT_REG(bankId)));

    gpioVal = RtlCheckBit(&bitMap, 0);

    if (!!gpioVal)
        reg |= GPIO_PIN_HIGH_MASK(pinNumber);
    else
        reg &= ~GPIO_PIN_HIGH_MASK(pinNumber);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: writing 0x%X to DAT (0x%llX)", reg, (ULONGLONG)(gpioContext->Base + GPIO_DAT_REG(bankId)));

    Write32((PULONG)(gpioContext->Base + GPIO_DAT_REG(bankId)), reg);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit");
    return STATUS_SUCCESS;
}

VOID
GPIOMaskUnmaskInterrupt(
    _In_ PGPIO_DEVICE_CONTEXT Context,
    _In_ BANK_ID bankId,
    _In_ PIN_NUMBER pinNumber,
    _In_ BOOLEAN Mask
)
{
    USHORT regOffset;
    ULONG reg;

    if (bankId <= GPIO_BANK_ID_ETC1 || bankId == GPIO_BANK_ID_GPQ0) {
        TraceEvents(TRACE_LEVEL_WARNING, TRACE_DRIVER, "%!FUNC!: Tried to operate interrupts on an unsupported bank %d!", bankId);
        return;
    }
    regOffset = GPIO_EMASK_REG(bankId - GPIO_BANK_ID_ETC1 - 1);

    reg = Read32((PULONG)(Context->Base + regOffset));

    if (Mask) {
        reg |= GPIO_INT_MASKED(pinNumber);
    }
    else {
        reg &= ~GPIO_INT_MASKED(pinNumber);
    }

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: writing 0x%X to EMASK (0x%llX)", reg, (ULONGLONG)(Context->Base + regOffset));

    Write32((PULONG)(Context->Base + regOffset), reg);
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIOEnableInterrupt(
    _In_ PVOID Context,
    _In_ PGPIO_ENABLE_INTERRUPT_PARAMETERS EnableParameters
    )
{
    NTSTATUS status;
    PGPIO_DEVICE_CONTEXT gpioContext;
    USHORT regOffset;
    ULONG reg;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    if (EnableParameters->Polarity != InterruptActiveHigh && EnableParameters->Polarity != InterruptActiveLow && EnableParameters->Polarity != InterruptActiveBoth) {
        status = STATUS_NOT_SUPPORTED;
        goto Exit;
    }

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;
    status = STATUS_SUCCESS;

    PIN_NUMBER pinNumber = EnableParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = EnableParameters->BankId / GPIO_PER_BANK;

    if (bankId <= GPIO_BANK_ID_ETC1 || bankId == GPIO_BANK_ID_GPQ0) {
        TraceEvents(TRACE_LEVEL_WARNING, TRACE_DRIVER, "%!FUNC!: Tried to enable an interrupt on an unsupported bank %d!", bankId);
        status = STATUS_NOT_SUPPORTED;
        goto Exit;
    }

    regOffset = GPIO_ECON_REG(bankId - GPIO_BANK_ID_ETC1 - 1);

    GPIO_CLX_AcquireInterruptLock(Context, EnableParameters->BankId);

    reg = Read32((PULONG)(gpioContext->Base + regOffset));

    // Edge-triggered interrupt
    if (EnableParameters->InterruptMode == Latched) {
        switch (EnableParameters->Polarity)
        {
        case InterruptFallingEdge:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_FALLING_EDGE);
            break;
        case InterruptRisingEdge:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_RISING_EDGE);
            break;
        case InterruptActiveBoth:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_BOTH_EDGE);
            break;
        }
    }
    else { // Level-triggered interrupt
        switch (EnableParameters->Polarity)
        {
        case InterruptActiveLow:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_LEVEL_LOW);
            break;
        case InterruptActiveHigh:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_LEVEL_HIGH);
            break;
        case InterruptActiveBoth: // What the hell
            status = STATUS_INVALID_PARAMETER;
            goto Exit;
            break;
        }
    }

    // Configure EINT
    status = GPIOConfigurePinWithFunctionConfig(gpioContext, bankId, pinNumber, EINT, GPIO_PIN_PULL_CONFIGURATION_NONE);

    // Unmask interrupt
    GPIOMaskUnmaskInterrupt(Context, bankId, pinNumber, FALSE);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: writing 0x%X to ECON (0x%llX)", reg, (ULONGLONG)(gpioContext->Base + regOffset));

    Write32((PULONG)(gpioContext->Base + regOffset), reg);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: GPIO[%d] bank %d interrupt enabled", pinNumber, bankId);

    GPIO_CLX_ReleaseInterruptLock(Context, EnableParameters->BankId);

Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);
    return status;
}

_Must_inspect_result_
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS
GPIODisableInterrupt(
    _In_ PVOID Context,
    _In_ PGPIO_DISABLE_INTERRUPT_PARAMETERS DisableParameters
)
{
    PGPIO_DEVICE_CONTEXT gpioContext;
    USHORT regOffset;
    NTSTATUS status;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;
    status = STATUS_SUCCESS;

    PIN_NUMBER pinNumber = DisableParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = DisableParameters->BankId / GPIO_PER_BANK;

    if (bankId <= GPIO_BANK_ID_ETC1 || bankId == GPIO_BANK_ID_GPQ0) {
        TraceEvents(TRACE_LEVEL_WARNING, TRACE_DRIVER, "%!FUNC!: Tried to disable an interrupt on an unsupported bank %d!", DisableParameters->BankId);
        status = STATUS_NOT_SUPPORTED;
        goto Exit;
    }

    regOffset = GPIO_EPEND_REG(bankId - GPIO_BANK_ID_ETC1 - 1);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: writing 0x%X to EPEND (0x%llX)", GPIO_INT_STATUS_MASK(DisableParameters->PinNumber), (ULONGLONG)(gpioContext->Base + regOffset));

    // Clear interrupt status
    Write32((PULONG)(gpioContext->Base + regOffset), GPIO_INT_STATUS_MASK(pinNumber));

    // Mask interrupt
    GPIOMaskUnmaskInterrupt(gpioContext, bankId, pinNumber, TRUE);

Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);

    return status;
}

NTSTATUS
GPIOReconfigureInterrupt(
    _In_ PVOID Context,
    _In_ PGPIO_RECONFIGURE_INTERRUPTS_PARAMETERS ReconfigureParameters
)
{
    PGPIO_DEVICE_CONTEXT gpioContext;
    ULONG reg;
    USHORT regOffset;
    NTSTATUS status;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");
    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;
    status = STATUS_SUCCESS;

    PIN_NUMBER pinNumber = ReconfigureParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = ReconfigureParameters->BankId / GPIO_PER_BANK;

    if (bankId <= GPIO_BANK_ID_ETC1 || bankId == GPIO_BANK_ID_GPQ0) {
        TraceEvents(TRACE_LEVEL_WARNING, TRACE_DRIVER, "%!FUNC!: Tried to reconfigure an interrupt on an unsupported bank %d!", bankId);
        status = STATUS_NOT_SUPPORTED;
        goto Exit;
    }
    regOffset = GPIO_ECON_REG(bankId - GPIO_BANK_ID_ETC1 - 1);

    reg = Read32((PULONG)(gpioContext->Base + regOffset));

    // Edge-triggered interrupt
    if (ReconfigureParameters->InterruptMode == Latched) {
        switch (ReconfigureParameters->Polarity)
        {
        case InterruptFallingEdge:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_FALLING_EDGE);
            break;
        case InterruptRisingEdge:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_RISING_EDGE);
            break;
        case InterruptActiveBoth:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_BOTH_EDGE);
            break;
        }
    }
    else { // Level-triggered interrupt
        switch (ReconfigureParameters->Polarity)
        {
        case InterruptActiveLow:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_LEVEL_LOW);
            break;
        case InterruptActiveHigh:
            reg &= ~GPIO_ECON_SIGNALING_METHOD_MASK(pinNumber);
            reg |= GPIO_ECON_SIGNALING_METHOD(pinNumber, GPIO_INT_LEVEL_HIGH);
            break;
        case InterruptActiveBoth: // What the hell
            status = STATUS_INVALID_PARAMETER;
            goto Exit;
            break;
        }
    }

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: writing 0x%X to ECON (0x%llX)", reg, (ULONGLONG)(gpioContext->Base + regOffset));

    Write32((PULONG)(gpioContext->Base + regOffset), reg);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: GPIO[%d] bank %d reconfigured", pinNumber, bankId);

Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);

    return status;
}

_Must_inspect_result_
_IRQL_requires_same_
NTSTATUS
GPIOMaskInterrupts(
    _In_ PVOID Context,
    _In_ PGPIO_MASK_INTERRUPT_PARAMETERS MaskParameters
)
{
    PGPIO_DEVICE_CONTEXT gpioContext;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");
    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;

    PIN_NUMBER pinNumber = MaskParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = MaskParameters->BankId / GPIO_PER_BANK;

    GPIOMaskUnmaskInterrupt(gpioContext, bankId, (USHORT)pinNumber, TRUE);
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "GPIO[%d] bank %d masked", (USHORT)pinNumber, bankId);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit");
    return STATUS_SUCCESS;
}

NTSTATUS
GPIOUnmaskInterrupt(
    _In_ PVOID Context,
    _In_ PGPIO_ENABLE_INTERRUPT_PARAMETERS UnmaskParameters
)
{
    PGPIO_DEVICE_CONTEXT gpioContext;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");
    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;

    PIN_NUMBER pinNumber = UnmaskParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = UnmaskParameters->BankId / GPIO_PER_BANK;

    GPIOMaskUnmaskInterrupt(gpioContext, bankId, pinNumber, FALSE);
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "GPIO[%d] bank %d unmasked", pinNumber, bankId);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit");

    return STATUS_SUCCESS;
}

_Must_inspect_result_
_IRQL_requires_same_
NTSTATUS
GPIOQueryActiveInterrupts(
    _In_ PVOID Context,
    _In_ PGPIO_QUERY_ACTIVE_INTERRUPTS_PARAMETERS QueryActiveParameters
)
{
    PGPIO_DEVICE_CONTEXT gpioContext;
    RTL_BITMAP EnabledBitMap;
    RTL_BITMAP ActiveBitMap;
    USHORT pin;
    ULONG reg;
    USHORT regOffset;
    NTSTATUS status;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Enter");

    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;
    status = STATUS_SUCCESS;

    PIN_NUMBER pinNumber = QueryActiveParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = QueryActiveParameters->BankId / GPIO_PER_BANK;

    if (bankId <= GPIO_BANK_ID_ETC1 || bankId == GPIO_BANK_ID_GPQ0) {
        TraceEvents(TRACE_LEVEL_WARNING, TRACE_DRIVER, "%!FUNC!: Tried to query interrupts from an unsupported bank %d!", bankId);
        goto Exit;
    }
    regOffset = GPIO_EPEND_REG(bankId - GPIO_BANK_ID_ETC1 - 1);

    RtlInitializeBitMap(&EnabledBitMap, (PULONG)&QueryActiveParameters->EnabledMask, FAKE_GPIO_PER_BANK);
    RtlInitializeBitMap(&ActiveBitMap, (PULONG)&QueryActiveParameters->ActiveMask, FAKE_GPIO_PER_BANK);

    pin = (USHORT)RtlFindSetBits(&EnabledBitMap, 1, 0);

    reg = Read32((PULONG)(gpioContext->Base + regOffset));

    if (reg & GPIO_INT_STATUS_MASK(pinNumber)) {
        RtlSetBits(&ActiveBitMap, pin, 1);
    }

Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);

    return status;
}

_Must_inspect_result_
_IRQL_requires_same_
NTSTATUS
GPIOClearActiveInterrupts(
    _In_ PVOID Context,
    _In_ PGPIO_CLEAR_ACTIVE_INTERRUPTS_PARAMETERS ClearParameters
)
{
    PGPIO_DEVICE_CONTEXT gpioContext;
    RTL_BITMAP clearActiveBitMap;
    ULONG currentBit;
    USHORT regOffset;
    NTSTATUS status;

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");
    gpioContext = (PGPIO_DEVICE_CONTEXT)Context;

    status = STATUS_SUCCESS;

    PIN_NUMBER pinNumber = ClearParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = ClearParameters->BankId / GPIO_PER_BANK;

    if (bankId < GPIO_BANK_ID_ETC1 || bankId > GPIO_BANK_ID_GPQ0) {
        TraceEvents(TRACE_LEVEL_WARNING, TRACE_DRIVER, "%!FUNC!: Tried to clear interrupts on an unsupported bank %d!", bankId);
        goto Exit;
    }
    regOffset = GPIO_EPEND_REG(bankId - GPIO_BANK_ID_ETC1 - 1);

    RtlInitializeBitMap(&clearActiveBitMap, (PULONG)&ClearParameters->ClearActiveMask, 64);

    currentBit = RtlFindSetBits(&clearActiveBitMap, 1, 0);

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC!: writing 0x%X to EPEND (0x%llX)", GPIO_INT_STATUS_MASK((USHORT)pinNumber), (ULONGLONG)(gpioContext->Base + regOffset));

    Write32((PULONG)(gpioContext->Base + regOffset), GPIO_INT_STATUS_MASK((USHORT)pinNumber));


Exit:
    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Exit, Status = %!STATUS!", status);
    return status;
}

VOID
GPIOEvtDriverUnload(
    _In_ WDFDRIVER Driver
    )
{
    NTSTATUS status;

    PAGED_CODE();

    status = GPIO_CLX_UnregisterClient(Driver);
    NT_ASSERT(NT_SUCCESS(status));
}

VOID
GPIOEvtDriverContextCleanup(
    _In_ WDFOBJECT DriverObject
    )
{
    UNREFERENCED_PARAMETER(DriverObject);

    PAGED_CODE();

    TraceEvents(TRACE_LEVEL_INFORMATION, TRACE_DRIVER, "%!FUNC! Entry");

    //
    // Stop WPP Tracing
    //
    WPP_CLEANUP(WdfDriverWdmGetDriverObject((WDFDRIVER)DriverObject));
}
