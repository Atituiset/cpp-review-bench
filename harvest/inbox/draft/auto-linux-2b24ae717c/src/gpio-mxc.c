// AUTO-DRAFT from torvalds/linux PR #ac59c6b3d27768be22c54422502bae5d156b56a1
  // <<< BUG ANCHOR
static int __init gpio_mxc_init(void)
{
	register_syscore(&mxc_gpio_syscore);

	return platform_driver_register(&mxc_gpio_driver);
}
subsys_initcall(gpio_mxc_init);
