#pragma once

#define CON_ACK              0x80u
#define CON_IRQ              0x20u
#define CON_PENDING          0x10u
#define CON_DIVIDE_BY_512    0x40u
#define STAT_BUSY            0x20u
#define STAT_ENABLE          0x10u
#define STAT_ARB             0x08u
#define STAT_NACK            0x01u
#define STAT_MASTER_RECEIVE  0x80u
#define STAT_MASTER_TRANSMIT 0xc0u

typedef struct
{
    ULONG Control;
    ULONG Status;
    ULONG Address;
    ULONG Data;
    ULONG LineControl;
} REGISTERS;
