## Samsung Exynos 7870 GPIO controller driver (for controllers with wakeup interrupts)

This is a driver for Samsung Exynos 7870 GPIO controller with wakeup interrupt type (one interrupt per pin for some banks and another shared interrupt per some other banks). It works in conjunction with the GPIO framework extension (GpioClx).

The driver supports interrupt handling, GPIO I/O operations and custom function configuring. However, it does not support idle power management and debouncing.

# Driver model

GpioClx is not really friendly with Samsung's GPIO controller design. Each bank (except the last one, but still, this is not enough) has to have a set amount of pins, but this GPIO controller might contain a different amount of GPIOs on different banks.

Downstream device tree source defines GPIO connections like this:

`<bank name>-<pin name>` (e.g. gpa0-1, which stands for pin 1 on GPA0)

But it's not really possible to define it this way in Windows and ACPI.

GPIO controllers with wakeup interrupts are a lot more tricky. GpioClx only supports either one interrupt per the entire controller or one interrupt per each bank. But the Samsung's GPIO controller with wakeup interrupt type has an interrupt for each **pin**. I couldn't think of any better idea than emulating 1 pin per bank here to simply not lose a lot of interrupts. Because of this, GpioClx passes stuff into functions like this:

```
Parameters->BankId - the actual pin number
Parameters->PinNumber - always 0
```

So almost every function has this:
```
    PIN_NUMBER pinNumber = ReadParameters->BankId % GPIO_PER_BANK;
    BANK_ID bankId = ReadParameters->BankId / GPIO_PER_BANK;
```
Those two values are the real bank ID and pin number. Those are used when writing to registers. However, note that GpioClx functions should still be given the original values in this case.

Because of this, an interrupt has to be specified for each pin in ACPI. To learn more about how to specify a GPIO controller/pin in ACPI, please check out the [DSDT GPIO controller definition sample](https://github.com/AistopGit/Exynos7870-Windows-Drivers/tree/main/Drivers/S5E7870GPIO/Wakeup/ACPISample/GPIO.asl).

# Credits

[Nikroks](https://github.com/N1kroks) and his [GPIO driver](https://github.com/WOA-Kona/Drivers/tree/main/src/GPIO) which this driver is based on.