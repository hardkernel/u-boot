/*
 * SPDX-License-Identifier:     GPL-2.0+
 *
 * (C) Copyright 2026 Hardkernel Co., Ltd
 */

#include <command.h>
#include <common.h>
#include <console.h>
#include <dm/ofnode.h>
#include <env.h>
#include <event.h>
#include <image.h>
#include <mapmem.h>
#include <net.h>
#include <uuid.h>
#include <asm/global_data.h>
#include <asm/arch/cpu.h>
#include <linux/string.h>

#ifdef CONFIG_SPL_BUILD
#include <asm/arch/cpu.h>
#include <spl.h>
#endif

DECLARE_GLOBAL_DATA_PTR;

#define ODROID_OTP_UUID_OFFSET	0xbf0
#define ODROID_OTP_UUID_SIZE	UUID_BIN_LEN
#define ODROID_OTP_MAC_OFFSET	(ODROID_OTP_UUID_SIZE - ARP_HLEN)

static u8 odroid_otp_uuid[ODROID_OTP_UUID_SIZE] __aligned(8);

#ifdef CONFIG_SPL_BUILD
void board_boot_order(u32 *spl_boot_list)
{
	int index = 0;

	printf("ROM boot mode: 0x%x\n", rtk_get_bootmode());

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
#endif

static int odroid_read_otp_uuid(void)
{
	int ret;
	int off_ret;

	ret = run_command("sf probe", 0);
	if (ret)
		return -EIO;

	ret = run_command("sf secure on", 0);
	if (ret)
		return -EIO;

	ret = run_commandf("sf read %lx %x %x",
			   (ulong)map_to_sysmem(odroid_otp_uuid),
			   ODROID_OTP_UUID_OFFSET, ODROID_OTP_UUID_SIZE);
	off_ret = run_command("sf secure off", 0);
	if (ret || off_ret)
		return -EIO;

	return 0;
}

static int odroid_set_otp_env(void)
{
	char mac_str[ARP_HLEN_ASCII + 1];
	char serial[UUID_STR_LEN + 1];
	const u8 *mac;
	int ret;

	ret = odroid_read_otp_uuid();
	if (ret)
		return ret;

	if (!memchr_inv(odroid_otp_uuid, 0xff, sizeof(odroid_otp_uuid)))
		return 0;

	uuid_bin_to_str(odroid_otp_uuid, serial, UUID_STR_FORMAT_STD);
	ret = env_set("serial#", serial);
	if (ret)
		return ret;

	mac = odroid_otp_uuid + ODROID_OTP_MAC_OFFSET;
	if (!is_valid_ethaddr(mac)) {
		printf("Invalid MAC address in OTP UUID: %pM\n", mac);
		return 0;
	}

	sprintf(mac_str, "%pM", mac);
	return env_set("ethaddr", mac_str);
}

static int odroid_set_mtd_env(void)
{
	int ret;

#ifdef CONFIG_MTDIDS_DEFAULT
	ret = env_set("mtdids", CONFIG_MTDIDS_DEFAULT);
	if (ret)
		return ret;
#endif

#ifdef CONFIG_MTDPARTS_DEFAULT
	ret = env_set("mtdparts", CONFIG_MTDPARTS_DEFAULT);
	if (ret)
		return ret;
#endif

	return 0;
}

static int odroid_set_recovery_bootcmd(void)
{
	ofnode node;

	if (rtk_get_bootmode() != 0x0)
		return 0;

	printf("USB recovery boot\n");

	node = ofnode_path("/config");
	if (!ofnode_valid(node))
		return -ENODEV;

	return ofnode_write_string(node, "bootcmd", "run boot_usb");
}

static int odroid_env_fixup(void)
{
	int ctrlc_prev;

	if (!(gd->flags & GD_FLG_ENV_DEFAULT))
		return 0;

	ctrlc_prev = disable_ctrlc(1);
	env_save();
	disable_ctrlc(ctrlc_prev);

	return 0;
}
EVENT_SPY_SIMPLE(EVT_SETTINGS_R, odroid_env_fixup);

int rtk_board_init(void)
{
	return 0;
}

#ifdef CONFIG_MISC_INIT_R
int rtk_misc_init_r(void)
{
	int ret;

	ret = odroid_set_recovery_bootcmd();
	if (ret)
		printf("Failed to set USB recovery boot command: %d\n", ret);

	ret = odroid_set_mtd_env();
	if (ret)
		printf("Failed to set MTD environment: %d\n", ret);

	ret = odroid_set_otp_env();
	if (ret)
		printf("Failed to set environment from OTP UUID: %d\n", ret);

	return 0;
}
#endif
