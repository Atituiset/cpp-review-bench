// AUTO-DRAFT from torvalds/linux PR #ce2a5e4ba8a6190fa5fe45cf506f4a32c0dffeec
.expected_cpu_id = 0x3368,
  // <<< BUG ANCHOR
	.ephy_reset_gpio = 36,
	.ephy_reset_gpio_flags = GPIOF_OUT_INIT_HIGH,
	.has_pci = 1,
	.has_uart0 = 1,
	.has_uart1 = 1,

	platform_device_register(&bcm63xx_gpio_leds);

	if (board.ephy_reset_gpio && board.ephy_reset_gpio_flags)
		gpio_request_one(board.ephy_reset_gpio,
				board.ephy_reset_gpio_flags, "ephy-reset");

	return 0;
}
