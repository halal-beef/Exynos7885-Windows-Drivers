## Samsung Exynos 7870 GPIO controller driver (for controllers with GPIO interrupts)

This is a driver for Samsung Exynos 7870 GPIO controller with non-wakeup interrupt type (one interrupt per controller). It works in conjunction with the GPIO framework extension (GpioClx).

The driver supports interrupt handling, GPIO I/O operations and custom function configuring. However, it does not support idle power management and debouncing.

# Driver model

GpioClx is not really friendly with Samsung's GPIO controller design. Each bank (except the last one, but still, this is not enough) has to have a set amount of pins, but this GPIO controller might contain a different amount of GPIOs on different banks.

Downstream device tree source defines GPIO connections like this:

`<bank name>-<pin name>` (e.g. gpa0-1, which stands for pin 1 on GPA0)

But it's not really possible to define it this way in Windows and ACPI.

Because of that, the driver maps 8 pins to every bank, even if it doesn't have such an amount. To learn more about how to specify a GPIO controller/pin in ACPI, please check out the [DSDT GPIO controller definition sample](https://github.com/AistopGit/Exynos7870-Windows-Drivers/tree/main/Drivers/S5E7870GPIO/Generic/ACPISample/GPIO.asl).

# Credits

[Nikroks](https://github.com/N1kroks) and his [GPIO driver](https://github.com/WOA-Kona/Drivers/tree/main/src/GPIO) which this driver is based on.