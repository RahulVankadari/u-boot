// SPDX-License-Identifier: BSD-3-Clause
/*
 * Clock drivers for Qualcomm Eliza
 *
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * Only the clocks the boot path needs are described here: the debug
 * UART (QUPv3 wrapper 2, SE5) and the eMMC controller (SDCC1). The
 * register offsets follow the Linux gcc-eliza driver.
 */

#include <clk-uclass.h>
#include <dm.h>
#include <errno.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <dt-bindings/clock/qcom,eliza-gcc.h>

#include "clock-qcom.h"

static const struct freq_tbl ftbl_gcc_qupv3_wrap2_s5_clk_src[] = {
	F(7372800, CFG_CLK_SRC_GPLL0_EVEN, 1, 384, 15625),
	F(14745600, CFG_CLK_SRC_GPLL0_EVEN, 1, 768, 15625),
	F(19200000, CFG_CLK_SRC_CXO, 1, 0, 0),
	F(29491200, CFG_CLK_SRC_GPLL0_EVEN, 1, 1536, 15625),
	F(32000000, CFG_CLK_SRC_GPLL0_EVEN, 1, 8, 75),
	F(48000000, CFG_CLK_SRC_GPLL0_EVEN, 1, 4, 25),
	F(51200000, CFG_CLK_SRC_GPLL0_EVEN, 1, 64, 375),
	F(61440000, CFG_CLK_SRC_GPLL0_EVEN, 1, 128, 625),
	F(64000000, CFG_CLK_SRC_GPLL0_EVEN, 1, 16, 75),
	F(75000000, CFG_CLK_SRC_GPLL0_EVEN, 4, 0, 0),
	F(80000000, CFG_CLK_SRC_GPLL0_EVEN, 1, 4, 15),
	F(96000000, CFG_CLK_SRC_GPLL0_EVEN, 1, 8, 25),
	F(100000000, CFG_CLK_SRC_GPLL0, 6, 0, 0),
	F(102400000, CFG_CLK_SRC_GPLL0_EVEN, 1, 128, 375),
	F(112000000, CFG_CLK_SRC_GPLL0_EVEN, 1, 28, 75),
	F(117964800, CFG_CLK_SRC_GPLL0_EVEN, 1, 6144, 15625),
	F(128000000, CFG_CLK_SRC_GPLL0, 1, 16, 75),
	{ }
};

static const struct freq_tbl ftbl_gcc_sdcc1_apps_clk_src[] = {
	F(144000, CFG_CLK_SRC_CXO, 16, 3, 25),
	F(400000, CFG_CLK_SRC_CXO, 12, 1, 4),
	F(20000000, CFG_CLK_SRC_GPLL0_EVEN, 5, 1, 3),
	F(25000000, CFG_CLK_SRC_GPLL0_EVEN, 12, 0, 0),
	F(50000000, CFG_CLK_SRC_GPLL0_EVEN, 6, 0, 0),
	F(100000000, CFG_CLK_SRC_GPLL0_EVEN, 3, 0, 0),
	/* TOFIX: 192 and 384 MHz need GPLL8, which is not set up here */
	{ }
};

static ulong eliza_set_rate(struct clk *clk, ulong rate)
{
	struct msm_clk_priv *priv = dev_get_priv(clk->dev);
	const struct freq_tbl *freq;

	switch (clk->id) {
	case GCC_QUPV3_WRAP2_S5_CLK: /* UART13 */
		freq = qcom_find_freq(ftbl_gcc_qupv3_wrap2_s5_clk_src, rate);
		clk_rcg_set_rate_mnd(priv->base, 0x1e640,
				     freq->pre_div, freq->m, freq->n, freq->src, 16);
		return freq->freq;
	case GCC_SDCC1_APPS_CLK:
		freq = qcom_find_freq(ftbl_gcc_sdcc1_apps_clk_src, rate);
		clk_rcg_set_rate_mnd(priv->base, 0xa9018,
				     freq->pre_div, freq->m, freq->n, freq->src, 8);
		return freq->freq;
	default:
		return 0;
	}
}

static const struct gate_clk eliza_clks[] = {
	GATE_CLK(GCC_QUPV3_WRAP2_S5_CLK,	0x52010, BIT(9)),
	GATE_CLK(GCC_QUPV3_WRAP_2_M_AHB_CLK,	0x52010, BIT(2)),
	GATE_CLK(GCC_QUPV3_WRAP_2_S_AHB_CLK,	0x52010, BIT(1)),
	GATE_CLK(GCC_SDCC1_AHB_CLK,		0xa9004, BIT(0)),
	GATE_CLK(GCC_SDCC1_APPS_CLK,		0xa9008, BIT(0)),
};

static int eliza_enable(struct clk *clk)
{
	struct msm_clk_priv *priv = dev_get_priv(clk->dev);

	return qcom_gate_clk_en(priv, clk->id);
}

static const struct qcom_reset_map eliza_gcc_resets[] = {
	[GCC_QUPV3_WRAPPER_2_BCR] = { 0x1e000 },
	[GCC_SDCC1_BCR] = { 0xa9000 },
};

static struct msm_clk_data eliza_gcc_data = {
	.resets = eliza_gcc_resets,
	.num_resets = ARRAY_SIZE(eliza_gcc_resets),
	.clks = eliza_clks,
	.num_clks = ARRAY_SIZE(eliza_clks),

	.enable = eliza_enable,
	.set_rate = eliza_set_rate,
};

static const struct udevice_id gcc_eliza_of_match[] = {
	{
		.compatible = "qcom,eliza-gcc",
		.data = (ulong)&eliza_gcc_data,
	},
	{ }
};

U_BOOT_DRIVER(gcc_eliza) = {
	.name		= "gcc_eliza",
	.id		= UCLASS_NOP,
	.of_match	= gcc_eliza_of_match,
	.bind		= qcom_cc_bind,
	.flags		= DM_FLAG_PRE_RELOC | DM_FLAG_DEFAULT_PD_CTRL_OFF,
};
