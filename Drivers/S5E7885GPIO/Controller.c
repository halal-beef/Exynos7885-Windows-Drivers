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

#include "Controller.h"

NTSTATUS
DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath)
{
    WDFDRIVER Driver;
    WDF_DRIVER_CONFIG config;
    NTSTATUS status;
    WDF_OBJECT_ATTRIBUTES attributes;
    GPIO_CLIENT_REGISTRATION_PACKET registrationPacket;



    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);

    WDF_DRIVER_CONFIG_INIT(&config, GPIOEvtDeviceAdd);
    config.EvtDriverUnload = GPIOEvtDriverUnload;

    status = WdfDriverCreate(DriverObject, RegistryPath, &attributes, &config, &Driver);

    if (!NT_SUCCESS(status))
    {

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
    registrationPacket.CLIENT_ConnectFunctionConfigPins = GPIOConnectFunctionConfigPins;
    registrationPacket.CLIENT_DisconnectFunctionConfigPins = GPIODisconnectFunctionConfigPins;

    registrationPacket.CLIENT_ReadGpioPins = GPIOReadGpioPins;
    registrationPacket.CLIENT_WriteGpioPins = GPIOWriteGpioPins;

    registrationPacket.CLIENT_EnableInterrupt = GPIOEnableInterrupt;
    registrationPacket.CLIENT_DisableInterrupt = GPIODisableInterrupt;
    registrationPacket.CLIENT_ReconfigureInterrupt = GPIOReconfigureInterrupt;

    registrationPacket.CLIENT_MaskInterrupts = GPIOMaskInterrupts;
    registrationPacket.CLIENT_UnmaskInterrupt = GPIOUnmaskInterrupt;

    registrationPacket.CLIENT_QueryActiveInterrupts = GPIOQueryActiveInterrupts;
    registrationPacket.CLIENT_ClearActiveInterrupts = GPIOClearActiveInterrupts;

    status = GPIO_CLX_RegisterClient(Driver, &registrationPacket, RegistryPath);


    return status;
}

NTSTATUS
GPIOEvtDeviceAdd(_In_ WDFDRIVER Driver, _Inout_ PWDFDEVICE_INIT DeviceInit)
{
    NTSTATUS status;
    WDF_OBJECT_ATTRIBUTES deviceAttributes;
    WDFDEVICE device;

    UNREFERENCED_PARAMETER(Driver);

    PAGED_CODE();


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

    return status;
}

static const UCHAR AlivePins[] = {3, 3, 8, 8, 8, 5};
static const UCHAR DispaudPins[] = {5, 4, 5};
static const UCHAR FsysPins[] = {4, 8, 6, 6};
static const UCHAR TopPins[] = {4, 3, 4, 4, 3, 6, 4, 5, 2, 2, 8, 8, 8, 2, 4, 8, 8};

static ULONG
GPIORead(PGPIO_DEVICE_CONTEXT c, ULONG offset)
{
    return READ_REGISTER_ULONG((PULONG)(c->Base + offset));
}

static VOID
GPIOWrite(PGPIO_DEVICE_CONTEXT c, ULONG offset, ULONG value)
{
    WRITE_REGISTER_ULONG((PULONG)(c->Base + offset), value);
}

static KIRQL
GPIOAcquire(PGPIO_DEVICE_CONTEXT c)
{
    KIRQL oldIrql = KeGetCurrentIrql();

    if (oldIrql < c->SynchronizeIrql)
        KeRaiseIrql(c->SynchronizeIrql, &oldIrql);

    KeAcquireSpinLockAtDpcLevel(&c->Lock);

    return oldIrql;
}

static VOID
GPIORelease(PGPIO_DEVICE_CONTEXT c, KIRQL oldIrql)
{
    KeReleaseSpinLockFromDpcLevel(&c->Lock);

    if (oldIrql < KeGetCurrentIrql())
        KeLowerIrql(oldIrql);
}

static BOOLEAN
GPIOResolvePin(
    PGPIO_DEVICE_CONTEXT c, BANK_ID logicalBank, PIN_NUMBER logicalPin, PULONG bank, PULONG pin)
{
#if GPIO_WAKEUP_CONTROLLER
    if (logicalPin != 0 || logicalBank >= c->PinCount)
        return FALSE;

    *bank = logicalBank / GPIO_PER_BANK;
    *pin = logicalBank % GPIO_PER_BANK;
#else
    *bank = logicalBank;
    *pin = logicalPin;
#endif
    return c->Base != 0 && *bank < c->BankCount && *pin < c->BankPinCounts[*bank];
}

static ULONG
GPIOValidMask(PGPIO_DEVICE_CONTEXT c, BANK_ID bank)
{
#if GPIO_WAKEUP_CONTROLLER
    ULONG physicalBank, pin;

    return GPIOResolvePin(c, bank, 0, &physicalBank, &pin) ? 1 : 0;
#else
    return bank < c->BankCount ? (1UL << c->BankPinCounts[bank]) - 1 : 0;
#endif
}

static BOOLEAN
GPIOInterruptBank(PGPIO_DEVICE_CONTEXT c, BANK_ID logicalBank, PULONG bank, PULONG shift)
{
#if GPIO_WAKEUP_CONTROLLER
    ULONG physicalBank, pin;

    if (!GPIOResolvePin(c, logicalBank, 0, &physicalBank, &pin) || physicalBank < 2)
        return FALSE;

    *bank = physicalBank - 2;
    *shift = pin;
#else
    if (logicalBank >= c->BankCount || c->Base == 0)
        return FALSE;

    *bank = logicalBank;
    *shift = 0;
#endif
    return TRUE;
}

static NTSTATUS
GPIOConfigurePin(PGPIO_DEVICE_CONTEXT c,
    BANK_ID logicalBank,
    PIN_NUMBER logicalPin,
    ULONG function,
    UCHAR pull,
    USHORT drive)
{
    ULONG bank, pin, width, mask, value, pullValue = 0, driveValue = 0;
    KIRQL oldIrql;

    if (!GPIOResolvePin(c, logicalBank, logicalPin, &bank, &pin) || function > 0xF)
        return STATUS_INVALID_PARAMETER;

    switch (pull)
    {
    case GPIO_PIN_PULL_CONFIGURATION_NONE:
        pullValue = 0;
        break;

    case GPIO_PIN_PULL_CONFIGURATION_PULLDOWN:
        pullValue = 1;
        break;

    case GPIO_PIN_PULL_CONFIGURATION_PULLUP:
        pullValue = 3;
        break;

    case GPIO_PIN_PULL_CONFIGURATION_DEFAULT:
        break;

    default:
        return STATUS_INVALID_PARAMETER;
    }

    switch (drive)
    {
    case 0:
        break;

    case 2:
        driveValue = 0;
        break;

    case 4:
        driveValue = 1;
        break;

    case 6:
        driveValue = 2;
        break;

    case 8:
        driveValue = 3;
        break;

    default:
        return STATUS_NOT_SUPPORTED;
    }

    width = (GPIO_WAKEUP_CONTROLLER && bank < 2) ? 2 : 4;
    mask = (1UL << width) - 1;
    oldIrql = GPIOAcquire(c);

    if (pull != GPIO_PIN_PULL_CONFIGURATION_DEFAULT)
    {
        value = GPIORead(c, GPIO_PULL_REG(bank));
        value = (value & ~(mask << (pin * width))) | (pullValue << (pin * width));
        GPIOWrite(c, GPIO_PULL_REG(bank), value);
    }

    if (drive != 0)
    {
        value = GPIORead(c, GPIO_DRV_REG(bank));
        value = (value & ~(mask << (pin * width))) | (driveValue << (pin * width));
        GPIOWrite(c, GPIO_DRV_REG(bank), value);
    }

    value = GPIORead(c, GPIO_CON_REG(bank));
    value = (value & ~(0xFUL << (pin * 4))) | (function << (pin * 4));
    GPIOWrite(c, GPIO_CON_REG(bank), value);
    GPIORelease(c, oldIrql);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOPrepareController(
    WDFDEVICE Device, PVOID Context, WDFCMRESLIST ResourcesRaw, WDFCMRESLIST ResourcesTranslated)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ACPI_EVAL_INPUT_BUFFER input = {0};
    ACPI_EVAL_OUTPUT_BUFFER output = {0};
    WDF_MEMORY_DESCRIPTOR inDescriptor, outDescriptor;
    NTSTATUS status;
    ULONG index;

    UNREFERENCED_PARAMETER(ResourcesRaw);

    input.Signature = ACPI_EVAL_INPUT_BUFFER_SIGNATURE;
    RtlCopyMemory(input.MethodName, "GCNT", sizeof(input.MethodName));
    WDF_MEMORY_DESCRIPTOR_INIT_BUFFER(&inDescriptor, &input, sizeof(input));
    WDF_MEMORY_DESCRIPTOR_INIT_BUFFER(&outDescriptor, &output, sizeof(output));
    status = WdfIoTargetSendIoctlSynchronously(WdfDeviceGetIoTarget(Device),
        NULL,
        IOCTL_ACPI_EVAL_METHOD,
        &inDescriptor,
        &outDescriptor,
        NULL,
        NULL);

    if (!NT_SUCCESS(status))
        return status;

    if (output.Signature != ACPI_EVAL_OUTPUT_BUFFER_SIGNATURE || output.Count != 1 ||
        output.Argument[0].Type != ACPI_METHOD_ARGUMENT_INTEGER ||
        output.Argument[0].Argument > MAXUSHORT)
        return STATUS_ACPI_INVALID_DATA;

    c->PinCount = (USHORT)output.Argument[0].Argument;
#if GPIO_WAKEUP_CONTROLLER
    if (c->PinCount != 45)
        return STATUS_ACPI_INVALID_DATA;

    c->BankPinCounts = AlivePins;
    c->BankCount = RTL_NUMBER_OF(AlivePins);
#else
    switch (c->PinCount)
    {
    case 24:
        c->BankPinCounts = DispaudPins;
        c->BankCount = RTL_NUMBER_OF(DispaudPins);
        break;

    case 32:
        c->BankPinCounts = FsysPins;
        c->BankCount = RTL_NUMBER_OF(FsysPins);
        break;

    case 136:
        c->BankPinCounts = TopPins;
        c->BankCount = RTL_NUMBER_OF(TopPins);
        break;

    default:
        return STATUS_ACPI_INVALID_DATA;
    }
#endif
    KeInitializeSpinLock(&c->Lock);
    c->SynchronizeIrql = DISPATCH_LEVEL;

    for (index = 0; index < WdfCmResourceListGetCount(ResourcesTranslated); index++)
    {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR resource =
            WdfCmResourceListGetDescriptor(ResourcesTranslated, index);

        if (resource == NULL)
            continue;

        if (resource->Type == CmResourceTypeInterrupt)
        {
            if (resource->u.Interrupt.Level > c->SynchronizeIrql)
                c->SynchronizeIrql = (KIRQL)resource->u.Interrupt.Level;

            continue;
        }

        if (resource->Type != CmResourceTypeMemory)
            continue;

        if (resource->u.Memory.Length < 0x1000 || c->Base != 0)
            return STATUS_DEVICE_CONFIGURATION_ERROR;

        c->Base = (ULONG_PTR)MmMapIoSpaceEx(
            resource->u.Memory.Start, resource->u.Memory.Length, PAGE_NOCACHE | PAGE_READWRITE);

        if (c->Base == 0)
            return STATUS_INSUFFICIENT_RESOURCES;

        c->Length = resource->u.Memory.Length;
    }

    return c->Base != 0 ? STATUS_SUCCESS : STATUS_DEVICE_CONFIGURATION_ERROR;
}

NTSTATUS
GPIOReleaseController(WDFDEVICE Device, PVOID Context)
{
    PGPIO_DEVICE_CONTEXT c = Context;

    UNREFERENCED_PARAMETER(Device);

    if (c->Base != 0)
    {
        MmUnmapIoSpace((PVOID)c->Base, c->Length);
        c->Base = 0;
        c->Length = 0;
    }

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOQueryControllerBasicInformation(PVOID Context, PCLIENT_CONTROLLER_BASIC_INFORMATION Information)
{
    PGPIO_DEVICE_CONTEXT c = Context;

    RtlZeroMemory(Information, sizeof(*Information));
    Information->Version = GPIO_CONTROLLER_BASIC_INFORMATION_VERSION;
    Information->Size = sizeof(*Information);
    Information->TotalPins = c->PinCount;
    Information->NumberOfPinsPerBank = GPIO_WAKEUP_CONTROLLER ? 1 : GPIO_PER_BANK;
    Information->Flags.MemoryMappedController = TRUE;
    Information->Flags.EmulateDebouncing = TRUE;

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOStartController(
    PVOID Context, BOOLEAN RestoreContext, WDF_POWER_DEVICE_STATE PreviousPowerState)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG bank, interruptBank, count;
    KIRQL oldIrql;

    UNREFERENCED_PARAMETER(RestoreContext);
    UNREFERENCED_PARAMETER(PreviousPowerState);

    oldIrql = GPIOAcquire(c);

    for (bank = GPIO_WAKEUP_CONTROLLER ? 2 : 0; bank < c->BankCount; bank++)
    {
        interruptBank = GPIO_WAKEUP_CONTROLLER ? bank - 2 : bank;
        count = (1UL << c->BankPinCounts[bank]) - 1;
        GPIOWrite(
            c, GPIO_EMASK_REG(interruptBank), GPIORead(c, GPIO_EMASK_REG(interruptBank)) | count);

        GPIOWrite(c, GPIO_EPEND_REG(interruptBank), count);
    }

    GPIORelease(c, oldIrql);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOStopController(PVOID Context, BOOLEAN SaveContext, WDF_POWER_DEVICE_STATE TargetState)
{
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(SaveContext);
    UNREFERENCED_PARAMETER(TargetState);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOConnectIoPins(PVOID Context, PGPIO_CONNECT_IO_PINS_PARAMETERS Parameters)
{
    ULONG index, function;
    NTSTATUS status;

    if (Parameters->VendorDataLength > 1 ||
        (Parameters->VendorDataLength != 0 && Parameters->VendorData == NULL))
        return STATUS_INVALID_PARAMETER;

    if (Parameters->VendorDataLength == 1)
        function = *(PUCHAR)Parameters->VendorData;
    else if (Parameters->ConnectMode == ConnectModeInput)
        function = 0;
    else if (Parameters->ConnectMode == ConnectModeOutput)
        function = 1;
    else
        return STATUS_NOT_SUPPORTED;

    for (index = 0; index < Parameters->PinCount; index++)
    {
        status = GPIOConfigurePin(Context,
            Parameters->BankId,
            Parameters->PinNumberTable[index],
            function,
            Parameters->PullConfiguration,
            Parameters->DriveStrength);

        if (!NT_SUCCESS(status))
            return status;
    }

    return STATUS_SUCCESS;
}

NTSTATUS
GPIODisconnectIoPins(PVOID Context, PGPIO_DISCONNECT_IO_PINS_PARAMETERS Parameters)
{
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(Parameters);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOConnectFunctionConfigPins(
    PVOID Context, PGPIO_CONNECT_FUNCTION_CONFIG_PINS_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG index, bank, pin, width, mask = 0, pull = 0, value;
    KIRQL oldIrql;

    if (!Parameters->PinCount || !Parameters->PinNumberTable ||
        Parameters->PinCount > GPIO_PER_BANK || Parameters->FunctionNumber > 0xF)
        return STATUS_INVALID_PARAMETER;

    if (Parameters->VendorDataLength)
        return STATUS_NOT_SUPPORTED;

    switch (Parameters->PullConfiguration)
    {
    case GPIO_PIN_PULL_CONFIGURATION_NONE:
        pull = 0;
        break;

    case GPIO_PIN_PULL_CONFIGURATION_PULLDOWN:
        pull = 1;
        break;

    case GPIO_PIN_PULL_CONFIGURATION_PULLUP:
        pull = 3;
        break;

    case GPIO_PIN_PULL_CONFIGURATION_DEFAULT:
        break;

    default:
        return STATUS_NOT_SUPPORTED;
    }

    for (index = 0; index < Parameters->PinCount; ++index)
    {
        if (!GPIOResolvePin(
                c, Parameters->BankId, Parameters->PinNumberTable[index], &bank, &pin) ||
            bank >= GPIO_MAX_BANKS || (mask & GPIO_BIT(pin)))
            return STATUS_INVALID_PARAMETER;

        mask |= GPIO_BIT(pin);
    }

    oldIrql = GPIOAcquire(c);

    for (index = 0; index < Parameters->PinCount; ++index)
    {
        GPIOResolvePin(c, Parameters->BankId, Parameters->PinNumberTable[index], &bank, &pin);

        if (c->FunctionState[bank][pin].Active)
        {
            GPIORelease(c, oldIrql);

            return STATUS_GPIO_INCOMPATIBLE_CONNECT_MODE;
        }
    }

    for (index = 0; index < Parameters->PinCount; ++index)
    {
        GPIO_FUNCTION_STATE *saved;

        GPIOResolvePin(c, Parameters->BankId, Parameters->PinNumberTable[index], &bank, &pin);
        width = (GPIO_WAKEUP_CONTROLLER && bank < 2) ? 2 : 4;
        saved = &c->FunctionState[bank][pin];
        saved->Function = (UCHAR)GPIOExtractField(GPIORead(c, GPIO_CON_REG(bank)), pin, 4);
        value = GPIORead(c, GPIO_PULL_REG(bank));
        saved->Pull = (UCHAR)GPIOExtractField(value, pin, width);

        if (Parameters->PullConfiguration != GPIO_PIN_PULL_CONFIGURATION_DEFAULT)
            GPIOWrite(c, GPIO_PULL_REG(bank), GPIOReplaceField(value, pin, width, pull));

        value = GPIORead(c, GPIO_CON_REG(bank));
        GPIOWrite(
            c, GPIO_CON_REG(bank), GPIOReplaceField(value, pin, 4, Parameters->FunctionNumber));

        saved->Active = TRUE;
    }

    GPIORelease(c, oldIrql);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIODisconnectFunctionConfigPins(
    PVOID Context, PGPIO_DISCONNECT_FUNCTION_CONFIG_PINS_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG index, bank, pin, width, value;
    KIRQL oldIrql;

    if (!Parameters->PinCount || !Parameters->PinNumberTable ||
        Parameters->PinCount > GPIO_PER_BANK)
        return STATUS_INVALID_PARAMETER;

    for (index = 0; index < Parameters->PinCount; ++index)
    {
        if (!GPIOResolvePin(
                c, Parameters->BankId, Parameters->PinNumberTable[index], &bank, &pin) ||
            bank >= GPIO_MAX_BANKS)
            return STATUS_INVALID_PARAMETER;
    }

    oldIrql = GPIOAcquire(c);

    for (index = 0; index < Parameters->PinCount; ++index)
    {
        GPIO_FUNCTION_STATE *saved;

        GPIOResolvePin(c, Parameters->BankId, Parameters->PinNumberTable[index], &bank, &pin);
        saved = &c->FunctionState[bank][pin];

        if (!saved->Active)
            continue;

        width = (GPIO_WAKEUP_CONTROLLER && bank < 2) ? 2 : 4;
        value = GPIORead(c, GPIO_CON_REG(bank));
        GPIOWrite(c, GPIO_CON_REG(bank), GPIOReplaceField(value, pin, 4, saved->Function));
        value = GPIORead(c, GPIO_PULL_REG(bank));
        GPIOWrite(c, GPIO_PULL_REG(bank), GPIOReplaceField(value, pin, width, saved->Pull));
        saved->Active = FALSE;
    }

    GPIORelease(c, oldIrql);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOReadGpioPins(PVOID Context, PGPIO_READ_PINS_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    PUCHAR buffer = Parameters->Buffer;
    ULONG bank, pin, index;
    RtlZeroMemory(buffer, (Parameters->PinCount + 7) / 8);

    for (index = 0; index < Parameters->PinCount; index++)
    {
        if (!GPIOResolvePin(c, Parameters->BankId, Parameters->PinNumberTable[index], &bank, &pin))
            return STATUS_INVALID_PARAMETER;

        if (GPIORead(c, GPIO_DAT_REG(bank)) & GPIO_BIT(pin))
            buffer[index / 8] |= (UCHAR)(1U << (index % 8));
    }

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOWriteGpioPins(PVOID Context, PGPIO_WRITE_PINS_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    PUCHAR buffer = Parameters->Buffer;
    ULONG bank, pin, index, value;
    KIRQL oldIrql;

    for (index = 0; index < Parameters->PinCount; index++)
    {
        if (!GPIOResolvePin(c, Parameters->BankId, Parameters->PinNumberTable[index], &bank, &pin))
            return STATUS_INVALID_PARAMETER;

        oldIrql = GPIOAcquire(c);
        value = GPIORead(c, GPIO_DAT_REG(bank));

        if (buffer[index / 8] & (1U << (index % 8)))
            value |= GPIO_BIT(pin);
        else
            value &= ~GPIO_BIT(pin);

        GPIOWrite(c, GPIO_DAT_REG(bank), value);
        GPIORelease(c, oldIrql);
    }

    return STATUS_SUCCESS;
}

static NTSTATUS
GPIOTrigger(KINTERRUPT_MODE mode, KINTERRUPT_POLARITY polarity, PULONG value)
{
    if (mode == Latched)
    {
        switch (polarity)
        {
        case InterruptActiveLow:
            *value = 2;

            return STATUS_SUCCESS;

        case InterruptActiveHigh:
            *value = 3;

            return STATUS_SUCCESS;

        case InterruptActiveBoth:
            *value = 4;

            return STATUS_SUCCESS;

        default:
            return STATUS_INVALID_PARAMETER;
        }
    }

    if (mode == LevelSensitive)
    {
        switch (polarity)
        {
        case InterruptActiveLow:
            *value = 0;

            return STATUS_SUCCESS;

        case InterruptActiveHigh:
            *value = 1;

            return STATUS_SUCCESS;

        default:
            return STATUS_INVALID_PARAMETER;
        }
    }

    return STATUS_INVALID_PARAMETER;
}

static NTSTATUS
GPIOSetInterrupt(PGPIO_DEVICE_CONTEXT c,
    BANK_ID logicalBank,
    PIN_NUMBER logicalPin,
    KINTERRUPT_MODE mode,
    KINTERRUPT_POLARITY polarity)
{
    ULONG bank, shift, physicalBank, pin, value, trigger;
    KIRQL oldIrql;
    NTSTATUS status;

    if (!GPIOResolvePin(c, logicalBank, logicalPin, &physicalBank, &pin) ||
        !GPIOInterruptBank(c, logicalBank, &bank, &shift))
        return STATUS_NOT_SUPPORTED;

    status = GPIOTrigger(mode, polarity, &trigger);

    if (!NT_SUCCESS(status))
        return status;

    oldIrql = GPIOAcquire(c);
    value = GPIORead(c, GPIO_ECON_REG(bank));
    value = (value & ~(0xFUL << (pin * 4))) | (trigger << (pin * 4));
    GPIOWrite(c, GPIO_ECON_REG(bank), value);
    GPIORelease(c, oldIrql);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOEnableInterrupt(PVOID Context, PGPIO_ENABLE_INTERRUPT_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG bank, shift, physicalBank, pin, trigger, function = 0xF;
    NTSTATUS status;
    KIRQL oldIrql;

    if (!GPIOResolvePin(c, Parameters->BankId, Parameters->PinNumber, &physicalBank, &pin) ||
        !GPIOInterruptBank(c, Parameters->BankId, &bank, &shift))
        return STATUS_NOT_SUPPORTED;

    status = GPIOTrigger(Parameters->InterruptMode, Parameters->Polarity, &trigger);

    if (!NT_SUCCESS(status))
        return status;

    if (Parameters->VendorDataLength > 1 ||
        (Parameters->VendorDataLength == 1 && Parameters->VendorData == NULL))
        return STATUS_INVALID_PARAMETER;

    if (Parameters->VendorDataLength == 1)
        function = *(PUCHAR)Parameters->VendorData;

    if (function != 0xF)
        return STATUS_NOT_SUPPORTED;

    status = GPIOConfigurePin(
        c, Parameters->BankId, Parameters->PinNumber, function, Parameters->PullConfiguration, 0);

    if (!NT_SUCCESS(status))
        return status;

    status = GPIOSetInterrupt(c,
        Parameters->BankId,
        Parameters->PinNumber,
        Parameters->InterruptMode,
        Parameters->Polarity);

    if (!NT_SUCCESS(status))
        return status;

    oldIrql = GPIOAcquire(c);
    GPIOWrite(c, GPIO_EPEND_REG(bank), GPIO_BIT(pin));
    GPIOWrite(c, GPIO_EMASK_REG(bank), GPIORead(c, GPIO_EMASK_REG(bank)) & ~GPIO_BIT(pin));
    GPIORelease(c, oldIrql);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIODisableInterrupt(PVOID Context, PGPIO_DISABLE_INTERRUPT_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG bank, shift, physicalBank, pin;
    KIRQL oldIrql;

    if (!GPIOResolvePin(c, Parameters->BankId, Parameters->PinNumber, &physicalBank, &pin) ||
        !GPIOInterruptBank(c, Parameters->BankId, &bank, &shift))
        return STATUS_NOT_SUPPORTED;

    oldIrql = GPIOAcquire(c);
    GPIOWrite(c, GPIO_EMASK_REG(bank), GPIORead(c, GPIO_EMASK_REG(bank)) | GPIO_BIT(pin));
    GPIOWrite(c, GPIO_EPEND_REG(bank), GPIO_BIT(pin));
    GPIORelease(c, oldIrql);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOReconfigureInterrupt(PVOID Context, PGPIO_RECONFIGURE_INTERRUPTS_PARAMETERS Parameters)
{
    return GPIOSetInterrupt(Context,
        Parameters->BankId,
        Parameters->PinNumber,
        Parameters->InterruptMode,
        Parameters->Polarity);
}

NTSTATUS
GPIOMaskInterrupts(PVOID Context, PGPIO_MASK_INTERRUPT_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG bank, shift, mask;
    KIRQL oldIrql;

    Parameters->FailedMask = Parameters->PinMask;

    if (!GPIOInterruptBank(c, Parameters->BankId, &bank, &shift))
        return STATUS_NOT_SUPPORTED;

    mask = ((ULONG)Parameters->PinMask & GPIOValidMask(c, Parameters->BankId)) << shift;
    oldIrql = GPIOAcquire(c);
    GPIOWrite(c, GPIO_EMASK_REG(bank), GPIORead(c, GPIO_EMASK_REG(bank)) | mask);
    // Flush the mask write before the parent interrupt can be re-enabled.
    (VOID)GPIORead(c, GPIO_EMASK_REG(bank));
    GPIORelease(c, oldIrql);
    Parameters->FailedMask = 0;

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOUnmaskInterrupt(PVOID Context, PGPIO_ENABLE_INTERRUPT_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG bank, shift, physicalBank, pin;
    KIRQL oldIrql;

    if (!GPIOResolvePin(c, Parameters->BankId, Parameters->PinNumber, &physicalBank, &pin) ||
        !GPIOInterruptBank(c, Parameters->BankId, &bank, &shift))
        return STATUS_NOT_SUPPORTED;

    oldIrql = GPIOAcquire(c);
    GPIOWrite(c, GPIO_EMASK_REG(bank), GPIORead(c, GPIO_EMASK_REG(bank)) & ~GPIO_BIT(pin));
    GPIORelease(c, oldIrql);

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOQueryActiveInterrupts(PVOID Context, PGPIO_QUERY_ACTIVE_INTERRUPTS_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG bank, shift;
    Parameters->ActiveMask = 0;

    if (!GPIOInterruptBank(c, Parameters->BankId, &bank, &shift))
        return STATUS_SUCCESS;

    // A level source can remain pending while its passive ISR is running.
    // Do not redispatch pins temporarily masked by GpioClx.
    Parameters->ActiveMask = GPIOActivePins(GPIORead(c, GPIO_EPEND_REG(bank)),
        GPIORead(c, GPIO_EMASK_REG(bank)),
        shift,
        (ULONG)Parameters->EnabledMask,
        GPIOValidMask(c, Parameters->BankId));

    return STATUS_SUCCESS;
}

NTSTATUS
GPIOClearActiveInterrupts(PVOID Context, PGPIO_CLEAR_ACTIVE_INTERRUPTS_PARAMETERS Parameters)
{
    PGPIO_DEVICE_CONTEXT c = Context;
    ULONG bank, shift, mask;

    Parameters->FailedClearMask = Parameters->ClearActiveMask;

    if (!GPIOInterruptBank(c, Parameters->BankId, &bank, &shift))
        return STATUS_NOT_SUPPORTED;

    mask = ((ULONG)Parameters->ClearActiveMask & GPIOValidMask(c, Parameters->BankId)) << shift;
    GPIOWrite(c, GPIO_EPEND_REG(bank), mask);
    (VOID)GPIORead(c, GPIO_EPEND_REG(bank));
    Parameters->FailedClearMask = 0;

    return STATUS_SUCCESS;
}

VOID
GPIOEvtDriverUnload(_In_ WDFDRIVER Driver)
{
    NTSTATUS status;

    PAGED_CODE();

    status = GPIO_CLX_UnregisterClient(Driver);
    NT_ASSERT(NT_SUCCESS(status));
}

