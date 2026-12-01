// AUTO-DRAFT from torvalds/linux PR #1ec0c4729b0d5827e0f1049295333cd07d8bf968
#define GPC_CLK_MAX		7
/* …（同文件无关代码省略）… */
struct imx_pm_domain {
	struct generic_pm_domain base;
	struct regmap *regmap;
	struct regulator *supply;
	struct clk *clk[GPC_CLK_MAX];
	int num_clks;
	unsigned int reg_offs;
	signed char cntr_pdn_bit;
	unsigned int ipg_rate_mhz;
};
/* …（同文件无关代码省略）… */
static void imx_pgc_put_clocks(struct imx_pm_domain *domain)
{
	int i;
  // <<< BUG ANCHOR
	for (i = domain->num_clks - 1; i >= 0; i--)
		clk_put(domain->clk[i]);
}
/* …（同文件无关代码省略）… */
#define GPC_PGC_DOMAIN_ARM	0
#define GPC_PGC_DOMAIN_PU	1
/* …（同文件无关代码省略）… */

static void imx_gpc_remove(struct platform_device *pdev)
{
	struct device_node *pgc_node;
	int ret;

	pgc_node = of_get_child_by_name(pdev->dev.of_node, "pgc");
/* …（同文件无关代码省略）… */
	if (!pgc_node) {
		of_genpd_del_provider(pdev->dev.of_node);

		ret = pm_genpd_remove(&imx_gpc_domains[GPC_PGC_DOMAIN_PU].base);
		if (ret) {
			dev_err(&pdev->dev, "Failed to remove PU power domain (%pe)\n",
				ERR_PTR(ret));
			return;
		}
		imx_pgc_put_clocks(&imx_gpc_domains[GPC_PGC_DOMAIN_PU]);

		ret = pm_genpd_remove(&imx_gpc_domains[GPC_PGC_DOMAIN_ARM].base);
		if (ret) {
			dev_err(&pdev->dev, "Failed to remove ARM power domain (%pe)\n",
				ERR_PTR(ret));
			return;
		}
	}
