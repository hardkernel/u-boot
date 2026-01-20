/*
 * SPDX-License-Identifier:     GPL-2.0+
 *
 * (C) Copyright 2026 Hardkernel Co., Ltd
 */

#include <command.h>
#include <common.h>
#include <image.h>
#include <asm/global_data.h>

DECLARE_GLOBAL_DATA_PTR;

unsigned long board_spl_mmc_get_uboot_raw_sector(struct mmc *mmc,
		unsigned long raw_sect)
{
	return 4096;
}

unsigned int spl_spi_get_uboot_offs(struct spi_flash *flash)
{
	return 0x200000;
}

int rtk_board_init(void)
{
	return 0;
}

#ifdef CONFIG_MISC_INIT_R
int rtk_misc_init_r(void)
{
	return 0;
}
#endif
