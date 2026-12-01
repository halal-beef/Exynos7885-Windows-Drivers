Device (GPI0)
{
    Name (_HID, "EXNS7881")
    Name (_UID, 0)
    Name (_CRS, ResourceTemplate ()
    {
        Memory32Fixed (ReadWrite, 0x11CB0000, 0x00001000)
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x20 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x21 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x22 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x23 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x24 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x25 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x26 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x27 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x28 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x29 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x2A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x2B }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x2C }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x2D }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x2E }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , ) { 0x2F }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30 }
    })
    Method (GCNT, 0, NotSerialized)
    {
        Return (45)
    }
}