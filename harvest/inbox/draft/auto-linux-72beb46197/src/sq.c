// AUTO-DRAFT from torvalds/linux PR #f2ff61f518c31c511059a2891418024190ad34ae
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>

struct sq_sysfs_attr {
	struct attribute attr;
	ssize_t (*show)(char *buf);
	ssize_t (*store)(const char *buf, size_t count);
};
/* …（同文件无关代码省略）… */
#define to_sq_sysfs_attr(a)	container_of(a, struct sq_sysfs_attr, attr)
/* …（同文件无关代码省略）… */
static ssize_t sq_sysfs_store(struct kobject *kobj, struct attribute *attr,
			      const char *buf, size_t count)
{
	struct sq_sysfs_attr *sattr = to_sq_sysfs_attr(attr);

	if (likely(sattr->store))
		return sattr->store(buf, count);

	return -EIO;
}
/* …（同文件无关代码省略）… */
	.store	= sq_sysfs_store,
};

static struct kobj_type ktype_percpu_entry = {
	.sysfs_ops	= &sq_sysfs_ops,
	.default_groups	= sq_sysfs_groups,
};
