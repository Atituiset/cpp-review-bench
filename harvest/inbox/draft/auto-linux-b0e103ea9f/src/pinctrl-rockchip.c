// AUTO-DRAFT from torvalds/linux PR #3bd415afc7dfad9805961743430bbaf51c4cbcec
#define IOMUX_WIDTH_4BIT	BIT(1)
#define IOMUX_SOURCE_PMU	BIT(2)
/* …（同文件无关代码省略）… */
#define IOMUX_WIDTH_2BIT	BIT(5)
/* …（同文件无关代码省略）… */
#define PIN_BANK_IOMUX_FLAGS_OFFSET_DRV_FLAGS_PULL_FLAGS(id, pins,	\
						label, iom0, iom1,	\
						iom2, iom3, offset0,	\
						offset1, offset2,	\
						offset3, drv0, drv1,	\
						drv2, drv3, pull0,	\
						pull1, pull2, pull3)	\
	{								\
		.bank_num	= id,					\
		.nr_pins	= pins,					\
		.name		= label,				\
		.iomux		= {					\
			{ .type = iom0, .offset = offset0 },		\
			{ .type = iom1, .offset = offset1 },		\
			{ .type = iom2, .offset = offset2 },		\
			{ .type = iom3, .offset = offset3 },		\
		},							\
		.drv		= {					\
			{ .drv_type = drv0, .offset = -1 },		\
			{ .drv_type = drv1, .offset = -1 },		\
			{ .drv_type = drv2, .offset = -1 },		\
			{ .drv_type = drv3, .offset = -1 },		\
		},							\
		.pull_type[0] = pull0,					\
		.pull_type[1] = pull1,					\
		.pull_type[2] = pull2,					\
		.pull_type[3] = pull3,					\
	}
/* …（同文件无关代码省略）… */
	if (ctrl->type == RV1103B && bank->bank_num == 2 && pin >= 12)
		return 0;
  // <<< BUG ANCHOR
	if (ctrl->type == RK3506) {
		if (bank->bank_num == 1)
			regmap = info->regmap_ioc1;
		else if (bank->bank_num == 4)
			return 0;
	}

	/* get basic quadrupel of mux registers and the correct reg inside */
	mux_type = bank->iomux[iomux_num].type;
/* …（同文件无关代码省略）… */
	if (ctrl->type == RV1103B && bank->bank_num == 2 && pin >= 12)
		return 0;

	if (ctrl->type == RK3506) {
		if (bank->bank_num == 1)
			regmap = info->regmap_ioc1;
		else if (bank->bank_num == 4)
			return 0;
	}

	/* get basic quadrupel of mux registers and the correct reg inside */
	mux_type = bank->iomux[iomux_num].type;
/* …（同文件无关代码省略）… */
#define RK3506_DRV_GPIO1_OFFSET		0x140
#define RK3506_DRV_GPIO2_OFFSET		0x180
#define RK3506_DRV_GPIO3_OFFSET		0x1c0
/* …（同文件无关代码省略）… */
	struct rockchip_pinctrl *info = bank->drvdata;
	int ret = 0;

	switch (bank->bank_num) {
	case 0:
		*regmap = info->regmap_pmu;
		if (pin_num > 24) {
			ret = -EINVAL;
		} else if (pin_num < 24) {
/* …（同文件无关代码省略）… */
		break;

	case 1:
		*regmap = info->regmap_ioc1;
		if (pin_num < 28)
			*reg = RK3506_DRV_GPIO1_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 2:
		*regmap = info->regmap_base;
		if (pin_num < 17)
			*reg = RK3506_DRV_GPIO2_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 3:
		*regmap = info->regmap_base;
		if (pin_num < 15)
			*reg = RK3506_DRV_GPIO3_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 4:
		*regmap = info->regmap_base;
		if (pin_num < 8 || pin_num > 11) {
			ret = -EINVAL;
		} else {
/* …（同文件无关代码省略）… */
#define RK3506_PULL_GPIO1_OFFSET	0x210
#define RK3506_PULL_GPIO2_OFFSET	0x220
#define RK3506_PULL_GPIO3_OFFSET	0x230
/* …（同文件无关代码省略）… */
	struct rockchip_pinctrl *info = bank->drvdata;
	int ret = 0;

	switch (bank->bank_num) {
	case 0:
		*regmap = info->regmap_pmu;
		if (pin_num > 24) {
			ret = -EINVAL;
		} else if (pin_num < 24) {
/* …（同文件无关代码省略）… */
		break;

	case 1:
		*regmap = info->regmap_ioc1;
		if (pin_num < 28)
			*reg = RK3506_PULL_GPIO1_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 2:
		*regmap = info->regmap_base;
		if (pin_num < 17)
			*reg = RK3506_PULL_GPIO2_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 3:
		*regmap = info->regmap_base;
		if (pin_num < 15)
			*reg = RK3506_PULL_GPIO3_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 4:
		*regmap = info->regmap_base;
		if (pin_num < 8 || pin_num > 11) {
			ret = -EINVAL;
		} else {
/* …（同文件无关代码省略）… */
#define RK3506_SMT_GPIO1_OFFSET		0x410
#define RK3506_SMT_GPIO2_OFFSET		0x420
#define RK3506_SMT_GPIO3_OFFSET		0x430
/* …（同文件无关代码省略）… */
	struct rockchip_pinctrl *info = bank->drvdata;
	int ret = 0;

	switch (bank->bank_num) {
	case 0:
		*regmap = info->regmap_pmu;
		if (pin_num > 24) {
			ret = -EINVAL;
		} else if (pin_num < 24) {
/* …（同文件无关代码省略）… */
		break;

	case 1:
		*regmap = info->regmap_ioc1;
		if (pin_num < 28)
			*reg = RK3506_SMT_GPIO1_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 2:
		*regmap = info->regmap_base;
		if (pin_num < 17)
			*reg = RK3506_SMT_GPIO2_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 3:
		*regmap = info->regmap_base;
		if (pin_num < 15)
			*reg = RK3506_SMT_GPIO3_OFFSET;
		else
			ret = -EINVAL;
		break;

	case 4:
		*regmap = info->regmap_base;
		if (pin_num < 8 || pin_num > 11) {
			ret = -EINVAL;
		} else {
/* …（同文件无关代码省略）… */
	case RK3328:
	case RK3368:
	case RK3399:
	case RK3528:
	case RK3562:
	case RK3568:
/* …（同文件无关代码省略）… */
#define RK3308B_GRF_SOC_CON13			0x608
#define RK3308B_GRF_SOC_CON15			0x610
/* …（同文件无关代码省略）… */
#define RK3308B_GRF_I2C3_IOFUNC_SRC_CTRL	(BIT(16 + 10) | BIT(10))
#define RK3308B_GRF_GPIO2A3_SEL_SRC_CTRL	(BIT(16 + 7)  | BIT(7))
#define RK3308B_GRF_GPIO2A2_SEL_SRC_CTRL	(BIT(16 + 3)  | BIT(3))
/* …（同文件无关代码省略）… */
#define RK3308B_GRF_GPIO2C0_SEL_SRC_CTRL	(BIT(16 + 11) | BIT(11))
#define RK3308B_GRF_GPIO3B3_SEL_SRC_CTRL	(BIT(16 + 7)  | BIT(7))
#define RK3308B_GRF_GPIO3B2_SEL_SRC_CTRL	(BIT(16 + 3)  | BIT(3))
/* …（同文件无关代码省略）… */
static int rk3308b_soc_sel_src_init(struct rockchip_pinctrl *info)
{
	int ret;

	ret = regmap_write(info->regmap_base, RK3308B_GRF_SOC_CON13,
			   RK3308B_GRF_I2C3_IOFUNC_SRC_CTRL |
			   RK3308B_GRF_GPIO2A3_SEL_SRC_CTRL |
			   RK3308B_GRF_GPIO2A2_SEL_SRC_CTRL);
	if (ret)
		return ret;

	return regmap_write(info->regmap_base, RK3308B_GRF_SOC_CON15,
			    RK3308B_GRF_GPIO2C0_SEL_SRC_CTRL |
			    RK3308B_GRF_GPIO3B3_SEL_SRC_CTRL |
			    RK3308B_GRF_GPIO3B2_SEL_SRC_CTRL);
}
/* …（同文件无关代码省略）… */
#define RK3308_GRF_CHIP_ID	0x800
/* …（同文件无关代码省略）… */
static int rk3308_soc_data_init(struct rockchip_pinctrl *info)
{
	struct rockchip_pin_ctrl *ctrl = info->ctrl;
	unsigned int chip_id;
	int ret;

	ret = regmap_read(info->regmap_base, RK3308_GRF_CHIP_ID, &chip_id);
	if (ret)
		return ret;

	switch (chip_id) {
	case 0xcea:
		/* Original RK3308, no changes needed */
		break;
	case 0x3308:
	case 0x3308c:
		ctrl->type = RK3308B;
		ctrl->iomux_recalced = rk3308b_mux_recalced_data;
		ctrl->niomux_recalced = ARRAY_SIZE(rk330
