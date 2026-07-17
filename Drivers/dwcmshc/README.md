# Samsung Exynos 7870 Mobile Storage Host Controller Driver

This is a driver for Mobile Storage Host Controller (MSHC) found in devices based on Samsung Exynos 7870 SoC. The driver works in conjunction with sdport.sys, which implements SD/SDIO/eMMC protocol and WDM interfaces, to provide the host register interface.

## Notes

This driver provides a functional miniport implementation for the Samsung Exynos 7870 Mobile Storage Host Controller. 

However, it does not have support for many more recent features such as:

- UHS-I speed modes.

- HS400

The driver contains dirty fixes, such as disabled PIO. It also does not support tuning.

## Credits

This driver is based on WoR Project's [dwcmshc](https://github.com/worproject/Rockchip-Windows-Drivers/tree/master/drivers/sd/dwcmshc).