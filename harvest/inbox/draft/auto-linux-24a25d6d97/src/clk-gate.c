// AUTO-DRAFT from torvalds/linux PR #2944e385122fcfe95b2c26dc0016304f90eca4ba
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static bool mtk_cg_uses_hwv(const struct clk_ops *ops)
{
	if (ops == &mtk_clk_gate_hwv_ops_setclr ||
	    ops == &mtk_clk_gate_hwv_ops_setclr_inv)
		return true;

	return false;
}
/* …（同文件无关代码省略）… */
	init.parent_names = gate->parent_name ? &gate->parent_name : NULL;
	init.num_parents = gate->parent_name ? 1 : 0;
	init.ops = gate->ops;
	if (mtk_cg_uses_hwv(init.ops) && !regmap_hwv)
		return dev_err_ptr_probe(
			dev, -ENXIO,
			"regmap not found for hardware voter clocks\n");

	cg->regmap = regmap;
	cg->regmap_hwv = regmap_hwv;
