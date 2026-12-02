#pragma once

#include <ntddk.h>
#include <wdf.h>
#include <SpbCx.h>

#include <reshub.h>

#include "Hardware.h"
#include "AddressPhase.h"

#define SOURCE_HZ                    200000000u
#define I2C_PRESCALER_NORMAL         16u
#define I2C_PRESCALER_LARGE          512u
#define I2C_MAX_DIVIDER              16u

#define I2C_BUS_IDLE_TIMEOUT_100NS   50000ull
#define I2C_IDLE_POLL_INTERVAL_100NS 10000ll
#define I2C_BYTE_TIMEOUT_100NS       1000000ll
#define I2C_BYTE_FAST_POLL_US        250u

#define I2C_MAX_SEQUENCE_TRANSFERS   256u
#define I2C_MAX_TRANSFER_LENGTH      65536u
#define I2C_MAX_DELAY_US             100000u

#define I2C_MIN_SPEED_HZ             100000u
#define I2C_MAX_SPEED_HZ             400000u
#define I2C_MAX_7BIT_ADDRESS         0x7fu

#define I2C_SERIAL_BUS_TYPE          0x01u
#define I2C_FLAG_10BIT_ADDRESS       0x01u
#define SERIAL_BUS_FLAG_SLAVE_MODE   0x01u

typedef struct
{
    REGISTERS *Regs;
    ULONG MapLength;

    BOOLEAN BusHeld;


} DEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(DEVICE_CONTEXT, DeviceContext)

typedef struct
{
    USHORT Address;
    ULONG Speed;
} TARGET_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(TARGET_CONTEXT, TargetContext)

#pragma pack(push, 1)
typedef struct
{
    PNP_SERIAL_BUS_DESCRIPTOR Header;
    ULONG Speed;
    USHORT Address;
} I2C_CONNECTION;
#pragma pack(pop)

DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD DeviceAdd;
EVT_WDF_DEVICE_PREPARE_HARDWARE PrepareHardware;
EVT_WDF_DEVICE_RELEASE_HARDWARE ReleaseHardware;
EVT_WDF_DEVICE_D0_ENTRY D0Entry;
EVT_WDF_DEVICE_D0_EXIT D0Exit;
EVT_SPB_TARGET_CONNECT TargetConnect;
EVT_SPB_CONTROLLER_READ Read;
EVT_SPB_CONTROLLER_WRITE Write;
EVT_SPB_CONTROLLER_SEQUENCE Sequence;
EVT_SPB_CONTROLLER_LOCK ControllerLock;
EVT_SPB_CONTROLLER_UNLOCK ControllerUnlock;
