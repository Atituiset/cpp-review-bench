// AUTO-DRAFT from torvalds/linux PR #ddcd92afaf4439d6cf6f4b5c29f0881cda4188db
	u32 val, reg;
	int uV;
  // <<< BUG ANCHOR
	if (!pctl->desc->io_bias_cfg_variant)
		return 0;

	uV = regulator_get_voltage(supply);
/* …（同文件无关代码省略）… */
	muxval = (readl(pctl->membase + reg) & mask) >> shift;

	/* Change muxing to GPIO INPUT mode if at reset value */
	if (pctl->flags & SUNXI_PINCTRL_NCAT2_REG_LAYOUT)
		disabled_mux = SUN4I_FUNC_DISABLED_NEW;
	else
		disabled_mux = SUN4I_FUNC_DISABLED_OLD;
/* …（同文件无关代码省略）… */
	if (IS_ERR(clk))
		return PTR_ERR(clk);

	/*
	 * Seed the output latch shadow from the hardware so pins the
	 * bootloader left in output mode keep their state; see
