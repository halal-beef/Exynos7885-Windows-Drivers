Device (I2C0)
{
    Name (_HID, "EXNS7882")
    Name (_UID, Zero)
    Name (_CCA, Zero)

    Name (_CRS, ResourceTemplate ()
    {
        Memory32Fixed (ReadWrite, 0x13830000, 0x00001000)
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , )
        {
            I2C0_GSI
        }
    })
}
