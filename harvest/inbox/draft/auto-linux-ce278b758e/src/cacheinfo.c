// AUTO-DRAFT from torvalds/linux PR #93204efc930bd7e1d6c4ac323e77b7d1bd856023
  // <<< BUG ANCHOR
int init_cache_level(unsigned int cpu)
{
	int cache_present = current_cpu_data.cache_leaves_present;
	struct cpu_cacheinfo *this_cpu_ci = get_cpu_cacheinfo(cpu);

	this_cpu_ci->num_levels =
		current_cpu_data.cache_leaves[cache_present - 1].level;
	this_cpu_ci->num_leaves = cache_present;

	return 0;
/* …（同文件无关代码省略）… */

int populate_cache_leaves(unsigned int cpu)
{
	int i, cache_present = current_cpu_data.cache_leaves_present;
	struct cpu_cacheinfo *this_cpu_ci = get_cpu_cacheinfo(cpu);
	struct cacheinfo *this_leaf = this_cpu_ci->info_list;
	struct cache_desc *cd, *cdesc = current_cpu_data.cache_leaves;

	for (i = 0; i < cache_present; i++) {
		cd = cdesc + i;
