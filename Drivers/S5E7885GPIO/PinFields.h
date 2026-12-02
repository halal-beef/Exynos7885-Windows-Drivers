#pragma once

static __inline ULONG
GPIOExtractField(ULONG Value, ULONG Pin, ULONG Width)
{
    return (Value >> (Pin * Width)) & ((1UL << Width) - 1);
}

static __inline ULONG
GPIOReplaceField(ULONG Value, ULONG Pin, ULONG Width, ULONG Field)
{
    ULONG mask = (1UL << Width) - 1;
    ULONG shift = Pin * Width;

    return (Value & ~(mask << shift)) | ((Field & mask) << shift);
}

static __inline ULONG
GPIOActivePins(ULONG Pending, ULONG Masked, ULONG Shift, ULONG Enabled, ULONG Valid)
{
    return ((Pending & ~Masked) >> Shift) & Enabled & Valid;
}