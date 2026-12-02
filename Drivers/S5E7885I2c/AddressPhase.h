#pragma once

#include "Hardware.h"

static __inline VOID
I2cProgramAddress(REGISTERS *Registers, USHORT Address, BOOLEAN Read, BOOLEAN RepeatedStart)
{
    ULONG mode = (Read ? STAT_MASTER_RECEIVE : STAT_MASTER_TRANSMIT) | STAT_ENABLE;
    ULONG control = READ_REGISTER_ULONG(&Registers->Control);

    control = (control | CON_ACK) & ~CON_IRQ;
    WRITE_REGISTER_ULONG(&Registers->Control, control);
    WRITE_REGISTER_ULONG(&Registers->Status, mode);
    WRITE_REGISTER_ULONG(&Registers->Data, (Address << 1) | (Read ? 1u : 0u));
    KeStallExecutionProcessor(1);

    if (!RepeatedStart)
    {
        WRITE_REGISTER_ULONG(&Registers->Control, (control & ~CON_PENDING) | CON_IRQ);
    }

    WRITE_REGISTER_ULONG(&Registers->Status, mode | STAT_BUSY);

    if (RepeatedStart)
    {
        // Release the previous byte only after the new START is programmed.
        WRITE_REGISTER_ULONG(&Registers->Control, (control & ~CON_PENDING) | CON_IRQ);
    }
}
