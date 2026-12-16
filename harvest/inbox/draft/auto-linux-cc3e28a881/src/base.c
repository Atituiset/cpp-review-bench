// AUTO-DRAFT from torvalds/linux PR #d74658b96e25068f71203c4be3d2c2c827f8b10c
static const struct nvkm_device_chip
nv180_chipset = {
	.name = "GH100",
	.bar      = { 0x00000001, tu102_bar_new },  // <<< BUG ANCHOR
	.fault    = { 0x00000001, tu102_fault_new },
	.fb       = { 0x00000001, gh100_fb_new },
	.fsp      = { 0x00000001, gh100_fsp_new },
/* …（同文件无关代码省略）… */
static const struct nvkm_device_chip
nv1a0_chipset = {
	.name = "GB100",
	.bar      = { 0x00000001, tu102_bar_new },
	.fb       = { 0x00000001, gb100_fb_new },
	.fsp      = { 0x00000001, gb100_fsp_new },
	.gsp      = { 0x00000001, gb100_gsp_new },
/* …（同文件无关代码省略）… */
static const struct nvkm_device_chip
nv1a2_chipset = {
	.name = "GB102",
	.bar      = { 0x00000001, tu102_bar_new },
	.fb       = { 0x00000001, gb100_fb_new },
	.fsp      = { 0x00000001, gb100_fsp_new },
	.gsp      = { 0x00000001, gb100_gsp_new },
/* …（同文件无关代码省略）… */
static const struct nvkm_device_chip
nv1b2_chipset = {
	.name = "GB202",
	.bar      = { 0x00000001, tu102_bar_new },
	.fb       = { 0x00000001, gb202_fb_new },
	.fsp      = { 0x00000001, gb202_fsp_new },
	.gsp      = { 0x00000001, gb202_gsp_new },
/* …（同文件无关代码省略）… */
static const struct nvkm_device_chip
nv1b3_chipset = {
	.name = "GB203",
	.bar      = { 0x00000001, tu102_bar_new },
	.fb       = { 0x00000001, gb202_fb_new },
	.fsp      = { 0x00000001, gb202_fsp_new },
	.gsp      = { 0x00000001, gb202_gsp_new },
/* …（同文件无关代码省略）… */
static const struct nvkm_device_chip
nv1b5_chipset = {
	.name = "GB205",
	.bar      = { 0x00000001, tu102_bar_new },
	.fb       = { 0x00000001, gb202_fb_new },
	.fsp      = { 0x00000001, gb202_fsp_new },
	.gsp      = { 0x00000001, gb202_gsp_new },
/* …（同文件无关代码省略）… */
static const struct nvkm_device_chip
nv1b6_chipset = {
	.name = "GB206",
	.bar      = { 0x00000001, tu102_bar_new },
	.fb       = { 0x00000001, gb202_fb_new },
	.fsp      = { 0x00000001, gb202_fsp_new },
	.gsp      = { 0x00000001, gb202_gsp_new },
/* …（同文件无关代码省略）… */
static const struct nvkm_device_chip
nv1b7_chipset = {
	.name = "GB207",
	.bar      = { 0x00000001, tu102_bar_new },
	.fb       = { 0x00000001, gb202_fb_new },
	.fsp      = { 0x00000001, gb202_fsp_new },
	.gsp      = { 0x00000001, gb202_gsp_new },
