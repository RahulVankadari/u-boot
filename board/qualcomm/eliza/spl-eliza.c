// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#include <asm/sections.h>
#include <blk.h>
#include <cpu_func.h>
#include <hang.h>
#include <init.h>
#include <mmc.h>
#include <part.h>
#include <spl.h>
#include <mach/spl.h>

#if defined(CONFIG_SPL_BUILD)

/* GPT partition that holds the FIT (TF-A BL31, OP-TEE BL32, U-Boot) */
#define ELIZA_SPL_FIT_PARTITION		"uefi_a"

/**
 * board_init_f() - SPL entry point for the Eliza CQS EVK.
 * @dummy: Unused.
 *
 * XBL has already initialised DDR before it loads the SPL, so this
 * follows the chainloaded-SPL flow and skips the pre-DDR/QCLIB path.
 */
void board_init_f(ulong dummy)
{
	int ret;

	memset(__bss_start, 0, __bss_end - __bss_start);

	qcom_spl_malloc_init_f();

	ret = spl_early_init();
	if (ret) {
		pr_debug("spl_early_init() failed (%d)\n", ret);
		goto fail;
	}

	preloader_console_init();

	board_init_r(NULL, 0);

	return;

fail:
	reset_cpu();
}

/**
 * spl_boot_device() - Get the SPL boot device for the Eliza CQS EVK.
 *
 * The CQS EVK boots from eMMC (SDCC1) only.
 * TODO: read the boot option XBL selected once a UFS variant is added.
 *
 * Return: BOOT_DEVICE_MMC1.
 */
u32 spl_boot_device(void)
{
	return BOOT_DEVICE_MMC1;
}

/**
 * spl_mmc_boot_partition() - Find the FIT partition on eMMC.
 * @mmc: MMC device the SPL loads from.
 * @boot_device: SPL boot device.
 *
 * The FIT is stored in the "uefi_a" GPT partition of the eMMC user
 * area, the slot that UEFI uses in the LE partition layout.
 *
 * Return: the partition number, or a negative error code.
 */
int spl_mmc_boot_partition(struct mmc *mmc, const u32 boot_device)
{
	struct disk_partition info;
	int partition;

	if (boot_device != BOOT_DEVICE_MMC1)
		return -ENODEV;

	partition = part_get_info_by_name(mmc_get_blk_desc(mmc),
					  ELIZA_SPL_FIT_PARTITION, &info);
	if (partition < 0) {
		printf("SPL: partition '%s' not found (%d)\n",
		       ELIZA_SPL_FIT_PARTITION, partition);
		return -ENOENT;
	}

	return partition;
}

#endif /* CONFIG_SPL_BUILD */
