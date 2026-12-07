// AUTO-DRAFT from torvalds/linux PR #530b1298053f061019cf07dc73e77ddd1448e96d
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

	/*
	 * If the ring buffer is a read only backup instance, it will be
	 * removed after dumping all data via pipe, because no readable data.
	 */
	bool free_on_close;
	struct work_struct	autoremove_work;
};

/* …（同文件无关代码省略）… */
struct event_filter {
	struct prog_entry __rcu	*prog;
	char			*filter_string;
};

struct event_subsystem {
