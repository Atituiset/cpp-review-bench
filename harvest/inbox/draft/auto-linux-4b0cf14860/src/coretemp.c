// AUTO-DRAFT from torvalds/linux PR #c612a7d4925cc4d005f011b4930e6543396f2ef1
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#define CORETEMP_NAME_LENGTH	28	/* String Length of attrs */
/* …（同文件无关代码省略）… */
struct temp_data {
	int temp;
	bool temp_valid;
	int tjmax;
	u64 last_updated;
	unsigned int cpu;
	int index;
	u32 cpu_core_id;
	u32 status_reg;
	int attr_size;
	struct device_attribute sd_attrs[TOTAL_ATTRS];
	char attr_name[TOTAL_ATTRS][CORETEMP_NAME_LENGTH];
	struct attribute *attrs[TOTAL_ATTRS + 1];
	struct attribute_group attr_group;
	struct mutex update_lock;
};
/* …（同文件无关代码省略）… */
struct platform_data {
	struct device		*hwmon_dev;
	u16			pkg_id;
	int			nr_cores;
	struct ida		ida;
	struct cpumask		cpumask;
	struct temp_data	*pkg_data;
	struct temp_data	**core_data;
	struct device_attribute name_attr;
};
/* …（同文件无关代码省略）… */
static bool is_pkg_temp_data(struct temp_data *tdata)
{
	return tdata->index < 0;
}
/* …（同文件无关代码省略）… */
	struct temp_data *tdata;

	if (!pdata->core_data) {
		int nr_cores = topology_num_cores_per_package();

		pdata->core_data = kzalloc_objs(struct temp_data *, nr_cores);
		if (!pdata->core_data)
			return NULL;
		pdata->nr_cores = nr_cores;
/* …（同文件无关代码省略）… */
{
	if (is_pkg_temp_data(tdata)) {
		pdata->pkg_data = NULL;
		kfree(pdata->core_data);
		pdata->core_data = NULL;
		pdata->nr_cores = 0;
	} else {
/* …（同文件无关代码省略）… */
	struct platform_data *pdata = platform_get_drvdata(pdev);

	ida_destroy(&pdata->ida);
	kfree(pdata->core_data);
	kfree(pdata);
	platform_device_unregister(pdev);
}
