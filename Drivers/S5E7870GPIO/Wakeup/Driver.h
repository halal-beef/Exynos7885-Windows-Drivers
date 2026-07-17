/*++

Copyright (c) Microsoft Corporation.  All rights reserved.
Copyright (c) 2025 N1kroks
Copyright (c) 2026 Aistop

    THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY
    KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A PARTICULAR
    PURPOSE.

Module Name:

    Driver.h

Environment:

    Kernel mode

--*/

#include <ntddk.h>
#include <wdf.h>
#include <initguid.h>
#include <gpioclx.h>

#include "trace.h"

EXTERN_C_START

#define BIT(x) (1U << (x))

#define FAKE_GPIO_PER_BANK 1
#define GPIO_PER_BANK 8

#define GPIO_BANK_SIZE 0x20

#define GPIO_BANK_FROM_PIN(p) ((p) / GPIO_PER_BANK)

// GPIO banks without interrupt support
#define GPIO_BANK_ID_ETC0 0
#define GPIO_BANK_ID_ETC1 1
#define GPIO_BANK_ID_GPQ0 5

//
// GPIO registers
//
#define GPIO_CON_REG(b)      (0x00 + ((b) * GPIO_BANK_SIZE))
#define GPIO_DAT_REG(b)      (0x04 + ((b) * GPIO_BANK_SIZE))
#define GPIO_PULL_REG(b)     (0x08 + ((b) * GPIO_BANK_SIZE))
#define GPIO_DRV_REG(b)      (0x0C + ((b) * GPIO_BANK_SIZE))
#define GPIO_PDN_CON_REG(b)  (0x10 + ((b) * GPIO_BANK_SIZE))
#define GPIO_PDN_PULL_REG(b) (0x14 + ((b) * GPIO_BANK_SIZE))

//
// Interrupt registers
//
#define GPIO_ECON_REG(b)     (0x700 + ((b) * 0x4))
#define GPIO_EFLTCON0_REG(b) (0x800 + ((b) * 0x4))
#define GPIO_EFLTCON1_REG(b) (0x804 + ((b) * 0x4))
#define GPIO_EMASK_REG(b)    (0x900 + ((b) * 0x4))
#define GPIO_EPEND_REG(b)    (0xA00 + ((b) * 0x4))

//
// GPIO register definitions
// 

// GPIO_PULL_REG
#define GPIO_PIN_PULL(p, u)   ((u) << ((p) * 2))
#define GPIO_PIN_PULL_MASK(p) GPIO_PIN_PULL((p), 0xF)

// GPIO_DRV_REG
#define GPIO_PIN_DRIVE_STRENGTH(p, s) ((s) << ((p) * 3))
#define GPIO_PIN_DRIVE_STRENGTH_MASK(p) GPIO_PIN_DRIVE_STRENGTH((p), 0x3)

#define GPIO_DRIVE_STRENGTH_1X 0x0
#define GPIO_DRIVE_STRENGTH_2X 0x1
#define GPIO_DRIVE_STRENGTH_3X 0x2
#define GPIO_DRIVE_STRENGTH_4X 0x3

// GPIO_CON_REG
#define GPIO_PIN_FUNC(p, f)   ((f) << ((p) * 4))
#define GPIO_PIN_FUNC_MASK(p) GPIO_PIN_FUNC((p), 0x4)

// GPIO_DAT_REG
#define GPIO_PIN_HIGH_MASK(p)    BIT(p)

//
// GPIO interrupt register definitions
// 

// GPIO_EMASK_REG
#define GPIO_INT_MASKED(p) BIT(p)

// GPIO_ECON_REG
#define GPIO_INT_LEVEL_LOW    0x0
#define GPIO_INT_LEVEL_HIGH   0x1
#define GPIO_INT_FALLING_EDGE 0x2
#define GPIO_INT_RISING_EDGE  0x3
#define GPIO_INT_BOTH_EDGE    0x4

#define GPIO_ECON_SIGNALING_METHOD(p, l)   ((l) << ((p) * 4))
#define GPIO_ECON_SIGNALING_METHOD_MASK(p) GPIO_ECON_SIGNALING_METHOD((p), 0x4)

// GPIO_EPEND_REG
#define GPIO_INT_STATUS_MASK(p) BIT(p)

//
// Other definitions
//
#define GPIO_DRIVE_STRENGTH_200MA 2
#define GPIO_DRIVE_STRENGTH_400MA 4
#define GPIO_DRIVE_STRENGTH_600MA 6
#define GPIO_DRIVE_STRENGTH_800MA 8

#define NO_PULL   0x0
#define PULL_DOWN 0x1
#define PULL_UP   0x3

#define INPUT  0x0
#define OUTPUT 0x1
#define EINT   0xF

#define GPIO_COUNT_ACPI_METHOD_NAME   "GCNT"

typedef struct _GPIO_DEVICE_CONTEXT
{
    ULONG_PTR Base;
    ULONG Length;
    USHORT PinCount;
} GPIO_DEVICE_CONTEXT, * PGPIO_DEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(GPIO_DEVICE_CONTEXT, DeviceGetContext)

DRIVER_INITIALIZE DriverEntry;
EVT_WDF_OBJECT_CONTEXT_CLEANUP GPIOEvtDriverContextCleanup;

EVT_WDF_DRIVER_DEVICE_ADD GPIOEvtDeviceAdd;
EVT_WDF_DRIVER_UNLOAD GPIOEvtDriverUnload;

GPIO_CLIENT_PREPARE_CONTROLLER GPIOPrepareController;
GPIO_CLIENT_RELEASE_CONTROLLER GPIOReleaseController;
GPIO_CLIENT_QUERY_CONTROLLER_BASIC_INFORMATION GPIOQueryControllerBasicInformation;

GPIO_CLIENT_START_CONTROLLER GPIOStartController;
GPIO_CLIENT_STOP_CONTROLLER GPIOStopController;

GPIO_CLIENT_CONNECT_IO_PINS GPIOConnectIoPins;
GPIO_CLIENT_DISCONNECT_IO_PINS GPIODisconnectIoPins;
GPIO_CLIENT_READ_PINS GPIOReadGpioPins;
GPIO_CLIENT_WRITE_PINS GPIOWriteGpioPins;

GPIO_CLIENT_ENABLE_INTERRUPT GPIOEnableInterrupt;
GPIO_CLIENT_DISABLE_INTERRUPT GPIODisableInterrupt;
GPIO_CLIENT_RECONFIGURE_INTERRUPT GPIOReconfigureInterrupt;

GPIO_CLIENT_MASK_INTERRUPTS GPIOMaskInterrupts;
GPIO_CLIENT_UNMASK_INTERRUPT GPIOUnmaskInterrupt;

GPIO_CLIENT_QUERY_ACTIVE_INTERRUPTS GPIOQueryActiveInterrupts;
GPIO_CLIENT_CLEAR_ACTIVE_INTERRUPTS GPIOClearActiveInterrupts;

GPIO_CLIENT_CONNECT_FUNCTION_CONFIG_PINS GPIOConnectFunctionConfigPins;
GPIO_CLIENT_DISCONNECT_FUNCTION_CONFIG_PINS GPIODisconnectFunctionConfigPins;

EXTERN_C_END
