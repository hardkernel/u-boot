/*
 * SPDX-License-Identifier:     GPL-2.0+
 *
 * (C) Copyright 2026 Hardkernel Co., Ltd
 */

#include <common.h>
#include <spl.h>
#include <asm/arch/cpu.h>

void board_boot_order(u32 *spl_boot_list)
{
	int index = 0;
	u32 bootmode = rtk_get_bootmode();

	printf("ROM boot mode: 0x%x\n", bootmode);

	if (bootmode == 0x0)
		spl_boot_list[index++] = BOOT_DEVICE_USB;

#if defined(CONFIG_SPL_MMC) && defined(CONFIG_RTK_MMC_DRIVER)
	spl_boot_list[index++] = BOOT_DEVICE_MMC1;
#endif

#ifdef CONFIG_SPI_RTK_SFC
	spl_boot_list[index++] = BOOT_DEVICE_SPI;
#endif

#if CONFIG_IS_ENABLED(USB_STORAGE)
	spl_boot_list[index++] = BOOT_DEVICE_USB;
#endif
	spl_boot_list[index++] = BOOT_DEVICE_NONE;
}

unsigned long board_spl_mmc_get_uboot_raw_sector(struct mmc *mmc,
		unsigned long raw_sect)
{
	return 4096;
}

unsigned int spl_spi_get_uboot_offs(struct spi_flash *flash)
{
	return 0x200000;
}
