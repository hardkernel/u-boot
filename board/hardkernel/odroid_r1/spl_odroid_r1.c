/*
 * SPDX-License-Identifier:     GPL-2.0+
 *
 * (C) Copyright 2026 Hardkernel Co., Ltd
 */

#include <common.h>
#include <spl.h>
#include <asm/arch/cpu.h>
#include <asm/gpio.h>
#include <asm/io.h>
#include <linux/bitops.h>

#define ISO_PINMUX_REG			0x9804e120
#define SCPU_EJTAG_LOC_MASK		GENMASK(25, 23)
#define MAIN2_PINMUX_REG		0x9804f208
#define ODROID_RED_LED_MUX_MASK		GENMASK(15, 12)
#define ODROID_RED_LED_GPIO		38
#define ODROID_BLUE_LED_GPIO		16

static int odroid_init_led(void)
{
	int ret;

	/* Release the hif_rdy/GPIO38 pad from SCPU EJTAG location 1. */
	clrbits_le32((void __iomem *)ISO_PINMUX_REG,
		     SCPU_EJTAG_LOC_MASK);

	/* GPIO38 shares the hif_rdy pad; select its GPIO function. */
	clrbits_le32((void __iomem *)MAIN2_PINMUX_REG,
		     ODROID_RED_LED_MUX_MASK);

	ret = gpio_request(ODROID_RED_LED_GPIO, "red");
	if (ret)
		return ret;

	ret = gpio_direction_output(ODROID_RED_LED_GPIO, 0);
	if (ret)
		return ret;

	ret = gpio_request(ODROID_BLUE_LED_GPIO, "blue");
	if (ret)
		return ret;

	return gpio_direction_output(ODROID_BLUE_LED_GPIO, 1);
}

void spl_board_init(void)
{
	int ret;

	preloader_console_init();

	ret = odroid_init_led();
	if (ret)
		printf("Failed to initialize LEDs: %d\n", ret);
}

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
