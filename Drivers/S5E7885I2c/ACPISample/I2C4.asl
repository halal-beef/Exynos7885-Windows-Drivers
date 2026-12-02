Device (I2C4)
{
    Name (_HID, "EXNS7882")
    Name (_UID, 4)
    Name (_CCA, Zero)

    Name (_CRS, ResourceTemplate ()
    {
        Memory32Fixed (ReadWrite, 0x13870000, 0x00001000)
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , )
        {
            284
        }

        PinFunction (Exclusive, PullUp, 2,
            "\\_SB.GPI3", 0, ResourceConsumer, , )
        {
            0x28,
            0x29
        }
    })
}
