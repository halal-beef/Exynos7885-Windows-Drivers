//
// For reference with downstream device tree:
//
// -------------------------------------------------------------------
// |   GPIO controller name  | Bank ID | Bank | Pins    | Pins (hex) |
// |-------------------------|---------|------|---------|------------|
// |  EXYNOS7870_GPIO_ALIVE  |    0    | ETC0 | 0-7     | 0x0-0x7    |
// |  EXYNOS7870_GPIO_ALIVE  |    1    | ETC1 | 8-15    | 0x8-0xF    |
// |  EXYNOS7870_GPIO_ALIVE  |    2    | GPA0 | 16-23   | 0x10-0x17  |
// |  EXYNOS7870_GPIO_ALIVE  |    3    | GPA1 | 24-31   | 0x18-0x1F  |
// |  EXYNOS7870_GPIO_ALIVE  |    4    | GPA2 | 32-39   | 0x20-0x27  |
// |  EXYNOS7870_GPIO_ALIVE  |    5    | GPQ0 | 40-47   | 0x28-0x2F  |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_ESE   |    0    | GPC7 | 0-7     | 0x0-0x7    |
// |-------------------------|---------|------|---------|------------|
// | EXYNOS7870_GPIO_DISPAUD |    0    | GPZ0 | 0-7     | 0x0-0x7    |
// | EXYNOS7870_GPIO_DISPAUD |    1    | GPZ1 | 8-15    | 0x8-0xF    |
// | EXYNOS7870_GPIO_DISPAUD |    2    | GPZ2 | 16-23   | 0x10-0x17  |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_FSYS  |    0    | GPR0 | 0-7     | 0x8-0xF    |
// |   EXYNOS7870_GPIO_FSYS  |    1    | GPR1 | 8-15    | 0x10-0x17  |
// |   EXYNOS7870_GPIO_FSYS  |    2    | GPR2 | 16-23   | 0x18-0x1F  |
// |   EXYNOS7870_GPIO_FSYS  |    3    | GPR3 | 24-31   | 0x20-0x27  |
// |   EXYNOS7870_GPIO_FSYS  |    4    | GPR4 | 32-39   | 0x28-0x2F  |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_MIF   |    0    | GPM0 | 0-7     | 0x0-0x7    |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_NFC   |    0    | GPC2 | 0-7     | 0x0-0x7    |
// |-------------------------|---------|------|---------|------------|
// |   EXYNOS7870_GPIO_TOP   |    0    | GPB0 | 0-7     | 0x0-0x7    |
// |   EXYNOS7870_GPIO_TOP   |    1    | GPC0 | 8-15    | 0x8-0xF    |
// |   EXYNOS7870_GPIO_TOP   |    2    | GPC1 | 16-23   | 0x10-0x17  |
// |   EXYNOS7870_GPIO_TOP   |    3    | GPC4 | 24-31   | 0x18-0x1F  |
// |   EXYNOS7870_GPIO_TOP   |    4    | GPC5 | 32-39   | 0x20-0x27  |
// |   EXYNOS7870_GPIO_TOP   |    5    | GPC6 | 40-47   | 0x28-0x2F  |
// |   EXYNOS7870_GPIO_TOP   |    6    | GPC8 | 48-55   | 0x30-0x37  |
// |   EXYNOS7870_GPIO_TOP   |    7    | GPC9 | 56-63   | 0x38-0x3F  |
// |   EXYNOS7870_GPIO_TOP   |    8    | GPD1 | 64-71   | 0x40-0x47  |
// |   EXYNOS7870_GPIO_TOP   |    9    | GPD2 | 72-79   | 0x48-0x4F  |
// |   EXYNOS7870_GPIO_TOP   |   10    | GPD3 | 80-87   | 0x50-0x57  |
// |   EXYNOS7870_GPIO_TOP   |   11    | GPD4 | 88-95   | 0x58-0x5F  |
// |         RESERVED        |   12    | RSRV | 96-103  | 0x60-0x67  |  <-- There is no GPIO bank at offset 0x180, don't use
// |   EXYNOS7870_GPIO_TOP   |   13    | GPE0 | 104-111 | 0x68-0x6F  |
// |   EXYNOS7870_GPIO_TOP   |   14    | GPF0 | 112-119 | 0x70-0x77  |
// |   EXYNOS7870_GPIO_TOP   |   15    | GPF1 | 120-127 | 0x78-0x7F  |
// |   EXYNOS7870_GPIO_TOP   |   16    | GPF2 | 128-135 | 0x80-0x87  |
// |   EXYNOS7870_GPIO_TOP   |   17    | GPF3 | 136-143 | 0x88-0x8F  |
// |   EXYNOS7870_GPIO_TOP   |   18    | GPF4 | 144-151 | 0x90-0x97  |
// |-------------------------|---------|------|---------|------------|
// |  EXYNOS7870_GPIO_TOUCH  |    0    | GPC3 | 0-7     | 0x0-0x7    |
// -------------------------------------------------------------------
//
// Controllers here and down below are sorted by downstream DTS order. To get the actual pin number when obtaining information from DTS, use the following formula:
//
//   (<pin number in the bank> + <bank starting pin number>),
//
// where <bank starting pin number> is the first number in the bank's pin range from the table above (e.g. 24 for GPC4, 16 for GPA0, 0 for GPC3 etc.).
// This formula derives from the following one:
//
//   (<pin number in the bank> + <bank ID> * 8),
//
// where 8 is the fixed GPIO per bank number. I prefer the first formula, doesn't require counting a lot.
// 
//
// For example, let's say we want to do I/O on SPI0's CS pin with GpioIo. In downstream DTS:
//
//   spi0-cs {
//       samsung,pins = "gpc6-1";
//       samsung,pin-function = <0x01>;
//       samsung,pin-pud = <0x03>;
//       samsung,pin-drv = <0x00>;
//   };
//
// This is GPC6's pin 1. Looking at the table from above, we can see that GPC6's starting pin is 40. So, the wanted pin number is going to be 40 + 1 = 41. So GpioIo is going to kind of look like this (random configuration ahead):
//
//   GpioIo (Exclusive, PullUp, 0, 0, , "\\_SB.GPI6", ,) {41}
//
// Same goes for GPIO interrupts:
//
//   GpioInt (Edge, ActiveBoth, Exclusive, PullUp, 5000, "\\_SB.GPI6", ,) {41}
//
// THESE TWO EXAMPLES DO NOT MEAN YOU SHOULD COPYPASTE AND CONFIGURE SPI0 LIKE THIS!
//
//
// Also, here's some information about pull, functions etc.
//
// Functions:
//   0x0 - input
//   0x1 - output
//   0xF - EINT
// other values are custom functions, it's fine to set them too
//
// PUD (pull configuration, not verified but should be):
//   0x0 - no pull
//   0x1 - pull down
//   0x2 - pull up
//
// DRV (drive strength, not verified but should be):
//   0x0 - 1x
//   0x1 - 2x
//   0x2 - 3x
//   0x3 - 4x
//
// Examples:
//
//   attn-input {
//       samsung,pins = "gpa0-4";
//       samsung,pin-function = <0x00>; // input
//       samsung,pin-pud = <0x00>;      // no pull
//       samsung,pin-drv = <0x00>;      // 1x drive strength
//       linux,phandle = <0x2a>;
//       phandle = <0x2a>;
//   };
//
//   attn-irq {
//       samsung,pins = "gpa0-4";
//       samsung,pin-function = <0x0f>; // EINT
//       samsung,pin-pud = <0x00>;      // no pull
//       samsung,pin-drv = <0x00>;      // 1x drive strength
//       linux,phandle = <0x29>;
//       phandle = <0x29>;
//   };
//
//   gnss-sensor-irq {
//       samsung,pins = "gpa2-3";
//       samsung,pin-function = <0x06>; // Custom function
//       samsung,pin-pud = <0x03>;      // pull up
//   };
//
//
// A custom function can be specified in VendorData. For example, to set 0xF (EINT), specify "RawDataBuffer() {0xF}":
//
// GpioInt (Edge, ActiveBoth, ExclusiveAndWake, PullNone, 0, "\\_SB.GPI0", 0, ResourceConsumer, , RawDataBuffer() {0xF}) { 16 } // Power button
//
// GpioIo (Exclusive, PullUp, 0, 0, , "\\_SB.GPI0", , RawDataBuffer() {0xF}) {41} // Something random
//
// If a custom function is specified, it will override any input/output setup.
//

// ALIVE GPIO controller
Device (GPI0)
{
    Name (_HID, "EXNS0001") // GPIO controller (wakeup)
    Name (_UID, 0)
    
    Method (_CRS, 0x0, NotSerialized) {
        Name (RBUF, ResourceTemplate ()
        {
            // ALIVE GPIO controller address space
            Memory32Fixed (ReadWrite, 0x139F0000, 0x00001000)

            // The wakeup controller driver emulates each pin as a bank for not losing any interrupts. Currently I can't think of a better way to get GpioClx to work with Samsung's GPIO interrupt design.
            // ETC0, ETC1 and GPQ0 do not support interrupts at all. Still, something has to be specified for them. GpioClx doesn't support shared edge-triggered interrupts too.
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } // Unused
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } // Unused
            Interrupt (ResourceConsumer, Edge, ActiveBoth, Exclusive, , , ) { 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27 } // GPA0 pin-dedicated interrupts
            Interrupt (ResourceConsumer, Edge, ActiveBoth, Exclusive, , , ) { 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F } // GPA1 pin-dedicated interrupts
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } // Shared interrupt for all GPA2 pins
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , ) { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } // Unused
        })

        Return (RBUF)
    }

    // GPIO pin count method
    Method (GCNT, 0x0, NotSerialized) {
        Return (48)
    }
}