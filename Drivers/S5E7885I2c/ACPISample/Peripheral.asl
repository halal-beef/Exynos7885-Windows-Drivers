Device (I2CP)
{
    Name (_HID, I2C_TARGET_HID)
    Name (_UID, Zero)

    Name (_CRS, ResourceTemplate ()
    {
        I2cSerialBus (
            I2C_TARGET_ADDRESS,
            ControllerInitiated,
            100000,
            AddressingMode7Bit,
            "\\_SB.I2C0",
            0,
            ResourceConsumer,
            ,
        )
    })
}
