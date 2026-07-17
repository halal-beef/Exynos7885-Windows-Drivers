## Windows drivers for Samsung Exynos 7870

This repository contains source code of Windows on Arm drivers for the Samsung Exynos 7870 platform. Those should be considered experimental and are likely not going to receive any updates unless there are critical bugs.

# Overview

| Driver | Description |
| --- | --- |
| [dwcmshc](https://github.com/AistopGit/Exynos7870-Windows-Drivers/tree/main/Drivers/dwcmshc) | DesignWare Mobile Storage Host Controller driver for internal eMMC (untested on SD, might not work) |
| [S5E7870GPIO](https://github.com/AistopGit/Exynos7870-Windows-Drivers/tree/main/Drivers/S5E7870GPIO/Generic) | Exynos 7870 GPIO controller driver for controllers with GPIO interrupts (non-wakeup) |
| [S5E7870GPIOWakeup](https://github.com/AistopGit/Exynos7870-Windows-Drivers/tree/main/Drivers/S5E7870GPIO/Wakeup) | Exynos 7870 GPIO controller driver for controllers with wakeup interrupts |