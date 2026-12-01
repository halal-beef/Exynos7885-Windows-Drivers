Device (GPI1)
{
    Name (_HID, "EXNS7880")
    Name (_UID, 1)
    Name (_CRS, ResourceTemplate ()
    {
        Memory32Fixed (ReadWrite, 0x148F0000, 0x00001000)
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0xA2 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0xA2 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0xA2 }
    })
    Method (GCNT, 0, NotSerialized)
    {
        Return (24)
    }
}
Device (GPI2)
{
    Name (_HID, "EXNS7880")
    Name (_UID, 2)
    Name (_CRS, ResourceTemplate ()
    {
        Memory32Fixed (ReadWrite, 0x13430000, 0x00001000)
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0xB6 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0xB6 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0xB6 }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0xB6 }
    })
    Method (GCNT, 0, NotSerialized)
    {
        Return (32)
    }
}
Device (GPI3)
{
    Name (_HID, "EXNS7880")
    Name (_UID, 3)
    Name (_CRS, ResourceTemplate ()
    {
        Memory32Fixed (ReadWrite, 0x139B0000, 0x00001000)
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
        Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x12A }
    })
    Method (GCNT, 0, NotSerialized)
    {
        Return (136)
    }
}
