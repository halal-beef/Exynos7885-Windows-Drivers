#include "Controller.h"

static ULONG
ReadReg(ULONG *Reg)
{
    return READ_REGISTER_ULONG(Reg);
}

static VOID
WriteReg(ULONG *Reg, ULONG Value)
{
    WRITE_REGISTER_ULONG(Reg, Value);
}

static VOID
Disable(DEVICE_CONTEXT *Context)
{
    WriteReg(&Context->Regs->Control, 0);
    WriteReg(&Context->Regs->Status, 0);
    Context->BusHeld = FALSE;
}

static NTSTATUS
WaitIdle(DEVICE_CONTEXT *Context)
{
    LARGE_INTEGER delay;
    ULONGLONG deadline = KeQueryInterruptTime() + I2C_BUS_IDLE_TIMEOUT_100NS;

    delay.QuadPart = -I2C_IDLE_POLL_INTERVAL_100NS;

    while (ReadReg(&Context->Regs->Status) & STAT_BUSY)
    {
        if (KeQueryInterruptTime() >= deadline)
        {
            return STATUS_IO_TIMEOUT;
        }

        KeDelayExecutionThread(KernelMode, FALSE, &delay);
    }

    return STATUS_SUCCESS;
}

static NTSTATUS
Stop(DEVICE_CONTEXT *Context)
{
    NTSTATUS status;

    WriteReg(&Context->Regs->Status, ReadReg(&Context->Regs->Status) & ~STAT_BUSY);
    WriteReg(&Context->Regs->Control, ReadReg(&Context->Regs->Control) & ~(CON_PENDING | CON_IRQ));
    status = WaitIdle(Context);
    Disable(Context);

    return status;
}

static NTSTATUS
WaitByte(DEVICE_CONTEXT *Context, BOOLEAN IgnoreNack, SPBREQUEST Request)
{
    LARGE_INTEGER delay;
    ULONGLONG deadline = KeQueryInterruptTime() + I2C_BYTE_TIMEOUT_100NS;
    ULONG state;
    ULONG fastPolls = 0;

    delay.QuadPart = -10000;
    while (!(ReadReg(&Context->Regs->Control) & CON_PENDING))
    {
        if (WdfRequestIsCanceled((WDFREQUEST)Request))
        {
            return STATUS_CANCELLED;
        }

        if (KeQueryInterruptTime() >= deadline)
        {
            return STATUS_IO_TIMEOUT;
        }

        if (fastPolls < I2C_BYTE_FAST_POLL_US)
        {
            KeStallExecutionProcessor(1);
            ++fastPolls;
        }
        else
        {
            KeDelayExecutionThread(KernelMode, FALSE, &delay);
        }
    }

    if (WdfRequestIsCanceled((WDFREQUEST)Request))
    {
        return STATUS_CANCELLED;
    }

    state = ReadReg(&Context->Regs->Status);

    if (state & STAT_ARB)
    {
        return STATUS_DEVICE_BUSY;
    }

    if (!IgnoreNack && (state & STAT_NACK))
    {
        return STATUS_DEVICE_PROTOCOL_ERROR;
    }

    return STATUS_SUCCESS;
}

static VOID
ResumeByte(DEVICE_CONTEXT *Context, BOOLEAN Ack)
{
    ULONG control;

    control = ReadReg(&Context->Regs->Control) & ~(CON_PENDING | CON_ACK);
    WriteReg(&Context->Regs->Control, control | CON_IRQ | (Ack ? CON_ACK : 0));
}

static NTSTATUS
Transfer(DEVICE_CONTEXT *Context,
    TARGET_CONTEXT *Target,
    SPBREQUEST Request,
    SPB_TRANSFER_DESCRIPTOR *Descriptor,
    PMDL Mdl,
    ULONG_PTR *Information)
{
    NTSTATUS status;
    BOOLEAN read = Descriptor->Direction == SpbTransferDirectionFromDevice;
    SIZE_T offset = 0;
    SIZE_T index;
    PUCHAR buffer = NULL;
    ULONG divider;
    ULONG prescaler = I2C_PRESCALER_NORMAL;
    LARGE_INTEGER delay;

    if (!Context->BusHeld)
    {
        status = WaitIdle(Context);

        if (!NT_SUCCESS(status))
        {
            return status;
        }

        divider = (SOURCE_HZ + prescaler * Target->Speed - 1) / (prescaler * Target->Speed);

        if (divider > I2C_MAX_DIVIDER)
        {
            prescaler = I2C_PRESCALER_LARGE;
            divider = (SOURCE_HZ + prescaler * Target->Speed - 1) / (prescaler * Target->Speed);
        }

        if (!divider || divider > I2C_MAX_DIVIDER)
        {
            return STATUS_NOT_SUPPORTED;
        }

        WriteReg(&Context->Regs->Control,
            CON_ACK | (prescaler == I2C_PRESCALER_LARGE ? CON_DIVIDE_BY_512 : 0) | (divider - 1));
    }

    if (Descriptor->DelayInUs)
    {
        delay.QuadPart = -(LONGLONG)Descriptor->DelayInUs * 10;
        KeDelayExecutionThread(KernelMode, FALSE, &delay);
    }

    if (WdfRequestIsCanceled((WDFREQUEST)Request))
    {
        return STATUS_CANCELLED;
    }

    I2cProgramAddress(Context->Regs, Target->Address, read, Context->BusHeld);
    Context->BusHeld = TRUE;
    status = WaitByte(Context, FALSE, Request);

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    for (index = 0; index < Descriptor->TransferLength; ++index)
    {

        while (Mdl && offset >= MmGetMdlByteCount(Mdl))
        {
            offset -= MmGetMdlByteCount(Mdl);
            Mdl = Mdl->Next;
            buffer = NULL;
        }

        if (!Mdl)
        {
            return STATUS_INVALID_BUFFER_SIZE;
        }

        if (!buffer)
        {
            buffer = MmGetSystemAddressForMdlSafe(Mdl, NormalPagePriority | MdlMappingNoExecute);
        }

        if (!buffer)
        {
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        if (!read)
        {
            WriteReg(&Context->Regs->Data, buffer[offset]);
            KeStallExecutionProcessor(1);
        }

        ResumeByte(Context, !read || index + 1 < Descriptor->TransferLength);
        status = WaitByte(Context, read && index + 1 == Descriptor->TransferLength, Request);

        if (!NT_SUCCESS(status))
        {
            return status;
        }

        if (read)
        {
            buffer[offset] = (UCHAR)ReadReg(&Context->Regs->Data);
        }

        ++offset;
        ++*Information;
    }

    return STATUS_SUCCESS;
}

static VOID
Execute(WDFDEVICE Device, SPBTARGET Target, SPBREQUEST Request, ULONG Count)
{
    DEVICE_CONTEXT *context = DeviceContext(Device);
    SPB_REQUEST_PARAMETERS parameters;
    SPB_TRANSFER_DESCRIPTOR descriptor;
    PMDL mdl;
    ULONG index;
    ULONG_PTR information = 0;
    NTSTATUS status = STATUS_SUCCESS;
    NTSTATUS stopStatus;

    SPB_REQUEST_PARAMETERS_INIT(&parameters);
    SpbRequestGetParameters(Request, &parameters);

    if (!Count || Count > I2C_MAX_SEQUENCE_TRANSFERS)
    {
        status = STATUS_INVALID_PARAMETER;
    }

    for (index = 0; NT_SUCCESS(status) && index < Count; ++index)
    {
        SPB_TRANSFER_DESCRIPTOR_INIT(&descriptor);
        SpbRequestGetTransferParameters(Request, index, &descriptor, &mdl);

        if (!descriptor.TransferLength || descriptor.TransferLength > I2C_MAX_TRANSFER_LENGTH ||
            descriptor.DelayInUs > I2C_MAX_DELAY_US ||
            (descriptor.Direction != SpbTransferDirectionFromDevice &&
                descriptor.Direction != SpbTransferDirectionToDevice))
        {
            status = STATUS_NOT_SUPPORTED;
        }
    }

    for (index = 0; NT_SUCCESS(status) && index < Count; ++index)
    {
        SPB_TRANSFER_DESCRIPTOR_INIT(&descriptor);
        SpbRequestGetTransferParameters(Request, index, &descriptor, &mdl);
        status = Transfer(context, TargetContext(Target), Request, &descriptor, mdl, &information);
    }

    if (!NT_SUCCESS(status) || parameters.Position == SpbRequestSequencePositionSingle ||
        parameters.Position == SpbRequestSequencePositionLast)
    {
        if (context->BusHeld)
        {
            // An arbitration loser must release the controller without issuing STOP.
            if (status == STATUS_DEVICE_BUSY)
            {
                Disable(context);
            }
            else
            {
                stopStatus = Stop(context);

                if (NT_SUCCESS(status))
                {
                    status = stopStatus;
                }
            }
        }
    }

    WdfRequestSetInformation((WDFREQUEST)Request, information);
    SpbRequestComplete(Request, status);
}

VOID
Read(WDFDEVICE Device, SPBTARGET Target, SPBREQUEST Request, size_t Length)
{
    UNREFERENCED_PARAMETER(Length);

    Execute(Device, Target, Request, 1);
}

VOID
Write(WDFDEVICE Device, SPBTARGET Target, SPBREQUEST Request, size_t Length)
{
    UNREFERENCED_PARAMETER(Length);

    Execute(Device, Target, Request, 1);
}

VOID
Sequence(WDFDEVICE Device, SPBTARGET Target, SPBREQUEST Request, ULONG Count)
{
    Execute(Device, Target, Request, Count);
}

VOID
ControllerLock(WDFDEVICE Device, SPBTARGET Target, SPBREQUEST Request)
{
    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(Target);

    SpbRequestComplete(Request, STATUS_SUCCESS);
}

VOID
ControllerUnlock(WDFDEVICE Device, SPBTARGET Target, SPBREQUEST Request)
{
    DEVICE_CONTEXT *context = DeviceContext(Device);

    UNREFERENCED_PARAMETER(Target);

    SpbRequestComplete(Request, context->BusHeld ? Stop(context) : STATUS_SUCCESS);
}

NTSTATUS
TargetConnect(WDFDEVICE Device, SPBTARGET Target)
{
    SPB_CONNECTION_PARAMETERS parameters;
    PRH_QUERY_CONNECTION_PROPERTIES_OUTPUT_BUFFER properties;
    I2C_CONNECTION connection;
    TARGET_CONTEXT *context = TargetContext(Target);

    UNREFERENCED_PARAMETER(Device);

    SPB_CONNECTION_PARAMETERS_INIT(&parameters);
    SpbTargetGetConnectionParameters(Target, &parameters);
    properties = parameters.ConnectionParameters;

    if (!properties || properties->PropertiesLength < sizeof(connection))
    {
        return STATUS_INVALID_PARAMETER;
    }

    RtlCopyMemory(&connection, properties->ConnectionProperties, sizeof(connection));

    if (connection.Header.SerialBusType != I2C_SERIAL_BUS_TYPE ||
        (connection.Header.TypeSpecificFlags & I2C_FLAG_10BIT_ADDRESS) ||
        (connection.Header.GeneralFlags & SERIAL_BUS_FLAG_SLAVE_MODE) ||
        connection.Address > I2C_MAX_7BIT_ADDRESS || connection.Speed < I2C_MIN_SPEED_HZ ||
        connection.Speed > I2C_MAX_SPEED_HZ)
    {
        return STATUS_NOT_SUPPORTED;
    }

    context->Address = connection.Address;
    context->Speed = connection.Speed;

    return STATUS_SUCCESS;
}

NTSTATUS
PrepareHardware(WDFDEVICE Device, WDFCMRESLIST Raw, WDFCMRESLIST Translated)
{
    DEVICE_CONTEXT *context = DeviceContext(Device);
    PCM_PARTIAL_RESOURCE_DESCRIPTOR memory = NULL;
    PCM_PARTIAL_RESOURCE_DESCRIPTOR resource;
    ULONG index;
    ULONG interrupts = 0;

    UNREFERENCED_PARAMETER(Raw);

    for (index = 0; index < WdfCmResourceListGetCount(Translated); ++index)
    {
        resource = WdfCmResourceListGetDescriptor(Translated, index);

        if (!resource)
        {
            return STATUS_DEVICE_CONFIGURATION_ERROR;
        }

        if (resource->Type == CmResourceTypeMemory)
        {
            if (memory)
            {
                return STATUS_DEVICE_CONFIGURATION_ERROR;
            }

            memory = resource;
        }

        if (resource->Type == CmResourceTypeInterrupt)
        {
            ++interrupts;
        }
    }

    if (!memory || memory->u.Memory.Length < sizeof(REGISTERS) || interrupts != 1)
    {
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    }

    context->MapLength = memory->u.Memory.Length;
    context->Regs =
        MmMapIoSpaceEx(memory->u.Memory.Start, context->MapLength, PAGE_READWRITE | PAGE_NOCACHE);

    return context->Regs ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
}

NTSTATUS
ReleaseHardware(WDFDEVICE Device, WDFCMRESLIST Resources)
{
    DEVICE_CONTEXT *context = DeviceContext(Device);

    UNREFERENCED_PARAMETER(Resources);

    if (context->Regs)
    {
        MmUnmapIoSpace(context->Regs, context->MapLength);
    }

    context->Regs = NULL;

    return STATUS_SUCCESS;
}

NTSTATUS
D0Entry(WDFDEVICE Device, WDF_POWER_DEVICE_STATE State)
{
    DEVICE_CONTEXT *context = DeviceContext(Device);

    UNREFERENCED_PARAMETER(State);

    Disable(context);
    WriteReg(&context->Regs->Address, 0);
    WriteReg(&context->Regs->LineControl, 0);

    return STATUS_SUCCESS;
}

NTSTATUS
D0Exit(WDFDEVICE Device, WDF_POWER_DEVICE_STATE State)
{
    UNREFERENCED_PARAMETER(State);

    Disable(DeviceContext(Device));

    return STATUS_SUCCESS;
}

NTSTATUS
DeviceAdd(WDFDRIVER Driver, PWDFDEVICE_INIT Init)
{
    WDFDEVICE device;
    WDF_OBJECT_ATTRIBUTES attributes;
    WDF_PNPPOWER_EVENT_CALLBACKS pnp;
    SPB_CONTROLLER_CONFIG config;
    NTSTATUS status;

    UNREFERENCED_PARAMETER(Driver);

    status = SpbDeviceInitConfig(Init);

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnp);
    pnp.EvtDevicePrepareHardware = PrepareHardware;
    pnp.EvtDeviceReleaseHardware = ReleaseHardware;
    pnp.EvtDeviceD0Entry = D0Entry;
    pnp.EvtDeviceD0Exit = D0Exit;
    WdfDeviceInitSetPnpPowerEventCallbacks(Init, &pnp);
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attributes, DEVICE_CONTEXT);
    attributes.ExecutionLevel = WdfExecutionLevelPassive;
    status = WdfDeviceCreate(&Init, &attributes, &device);

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    SPB_CONTROLLER_CONFIG_INIT(&config);
    config.ControllerDispatchType = WdfIoQueueDispatchSequential;
    config.PowerManaged = WdfTrue;
    config.EvtSpbTargetConnect = TargetConnect;
    config.EvtSpbIoRead = Read;
    config.EvtSpbIoWrite = Write;
    config.EvtSpbIoSequence = Sequence;
    config.EvtSpbControllerLock = ControllerLock;
    config.EvtSpbControllerUnlock = ControllerUnlock;
    status = SpbDeviceInitialize(device, &config);

    if (!NT_SUCCESS(status))
    {
        return status;
    }

    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attributes, TARGET_CONTEXT);
    SpbControllerSetTargetAttributes(device, &attributes);
    return STATUS_SUCCESS;
}

NTSTATUS
DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
    WDF_DRIVER_CONFIG config;

    WDF_DRIVER_CONFIG_INIT(&config, DeviceAdd);

    return WdfDriverCreate(
        DriverObject, RegistryPath, WDF_NO_OBJECT_ATTRIBUTES, &config, WDF_NO_HANDLE);
}
