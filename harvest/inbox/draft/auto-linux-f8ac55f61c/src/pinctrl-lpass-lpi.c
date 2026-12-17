// AUTO-DRAFT from torvalds/linux PR #ddcd92afaf4439d6cf6f4b5c29f0881cda4188db
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>

#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/seq_file.h>
#include <linux/cleanup.h>

/* …（同文件无关代码省略）… */
#define MAX_NR_GPIO		32
/* …（同文件无关代码省略）… */
struct lpi_pinctrl {
	struct device *dev;
	struct pinctrl_dev *ctrl;
	struct gpio_chip chip;
	struct pinctrl_desc desc;
	char __iomem *tlmm_base;
	char __iomem *slew_base;
	/* Protects from concurrent register updates */
	struct mutex lock;
	DECLARE_BITMAP(ever_gpio, MAX_NR_GPIO);
	const struct lpi_pinctrl_variant_data *data;
};

static void __iomem *lpi_gpio_reg(struct lpi_pinctrl *state,
				  unsigned int pin, unsigned int addr)
{
	u32 pin_offset;

	if (state->data->flags & LPI_FLAG_USE_PREDEFINED_PIN_OFFSET)
		pin_offset = state->data->groups[pin].pin_offset;
	else
		pin_offset = LPI_TLMM_REG_OFFSET * pin;

	return state->tlmm_base + pin_offset + addr;
}
/* …（同文件无关代码省略）… */
static void lpi_gpio_read_reg(struct lpi_pinctrl *state,
			      unsigned int pin, unsigned int addr, u32 *val)
{
	*val = ioread32(lpi_gpio_reg(state, pin, addr));
}
/* …（同文件无关代码省略）… */
static int lpi_gpio_read(struct lpi_pinctrl *state, unsigned int pin,
			 unsigned int addr, u32 *val)
{
	int ret;

	ret = pm_runtime_resume_and_get(state->dev);
	if (ret < 0)
		return ret;

	lpi_gpio_read_reg(state, pin, addr, val);

	return pm_runtime_put_autosuspend(state->dev);
}
/* …（同文件无关代码省略）… */
static int lpi_gpio_get_functions_count(struct pinctrl_dev *pctldev)
{
	struct lpi_pinctrl *pctrl = pinctrl_dev_get_drvdata(pctldev);

	return pctrl->data->nfunctions;
}
/* …（同文件无关代码省略）… */
static const char *lpi_gpio_get_function_name(struct pinctrl_dev *pctldev,
					      unsigned int function)
{
	struct lpi_pinctrl *pctrl = pinctrl_dev_get_drvdata(pctldev);

	return pctrl->data->functions[function].name;
}
/* …（同文件无关代码省略）… */
static int lpi_gpio_get_function_groups(struct pinctrl_dev *pctldev,
					unsigned int function,
					const char *const **groups,
					unsigned *const num_qgroups)
{
	struct lpi_pinctrl *pctrl = pinctrl_dev_get_drvdata(pctldev);

	*groups = pctrl->data->functions[function].groups;
	*num_qgroups = pctrl->data->functions[function].ngroups;

	return 0;
}
/* …（同文件无关代码省略）… */
	return pm_runtime_put_autosuspend(pctrl->dev);
}

static const struct pinmux_ops lpi_gpio_pinmux_ops = {
	.get_functions_count	= lpi_gpio_get_functions_count,
	.get_function_name	= lpi_gpio_get_function_name,
	.get_function_groups	= lpi_gpio_get_function_groups,
/* …（同文件无关代码省略）… */
	int pull;
	int ret;

	ret = lpi_gpio_read(state, pin, LPI_GPIO_CFG_REG, &ctl_reg);
	if (ret)
		return ret;
/* …（同文件无关代码省略）… */
static int lpi_gpio_get(struct gpio_chip *chip, unsigned int pin)
{
	struct lpi_pinctrl *state = gpiochip_get_data(chip);
	u32 val;
	int ret;

	ret = lpi_gpio_read(state, pin, LPI_GPIO_VALUE_REG, &val);
	if (ret)
		return ret;

	return val & LPI_GPIO_VALUE_IN_MASK;
}
/* …（同文件无关代码省略）… */
static unsigned int lpi_regval_to_drive(u32 val)
{
	return (val + 1) * 2;
}
/* …（同文件无关代码省略）… */
static void lpi_gpio_dbg_show_one(struct seq_file *s,
				  struct pinctrl_dev *pctldev,
				  struct gpio_chip *chip,
				  unsigned int offset,
				  unsigned int gpio)
{
	struct lpi_pinctrl *state = gpiochip_get_data(chip);
	struct pinctrl_pin_desc pindesc;
	unsigned int func;
	int is_out;
	int value;
	int drive;
	int pull;
	u32 ctl_reg;

	static const char * const pulls[] = {
		"no pull",
		"pull down",
		"keeper",
		"pull up"
	};

	pctldev = pctldev ? : state->ctrl;
	pindesc = pctldev->desc->pins[offset];
	if (lpi_gpio_read(state, offset, LPI_GPIO_CFG_REG, &ctl_reg))
		return;

	is_out = ctl_reg & LPI_GPIO_OE_MASK;

	func = FIELD_GET(LPI_GPIO_FUNCTION_MASK, ctl_reg);
	drive = FIELD_GET(LPI_GPIO_OUT_STRENGTH_MASK, ctl_reg);
	pull = FIELD_GET(LPI_GPIO_PULL_MASK, ctl_reg);

	value = lpi_gpio_get(chip, offset);

	seq_printf(s, " %-8s: %-3s", pindesc.name, is_out ? "out" : "in");
	seq_printf(s, " %-4s func%d", str_high_low(value), func);
	seq_printf(s, " %dmA", lpi_regval_to_drive(drive));
	seq_printf(s, " %s", pulls[pull]);
}

static void lpi_gpio_dbg_show(struct seq_file *s, struct gpio_chip *chip)
{
	unsigned int gpio = chip->base;
	unsigned int i;

	for (i = 0; i < chip->ngpio; i++, gpio++) {
		lpi_gpio_dbg_show_one(s, NULL, chip, i, gpio);
		seq_puts(s, "\n");
	}
/* …（同文件无关代码省略）… */
	.dbg_show		= lpi_gpio_dbg_show,
};

static int lpi_build_pin_desc_groups(struct lpi_pinctrl *pctrl)
{
	int i, ret;
/* …（同文件无关代码省略）… */
	pctrl->data = data;
	pctrl->dev = &pdev->dev;

	pctrl->tlmm_base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(pctrl->tlmm_base))
		return dev_err_probe(dev, PTR_ERR(pctrl->tlmm_base),
