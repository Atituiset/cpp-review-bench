// AUTO-DRAFT from torvalds/linux PR #ee7f1a0b2eb3589f4d35f49c492af03362f90fff
#define STINGER_MAX_LENGTH 8
/* …（同文件无关代码省略）… */
struct stinger {
	struct input_dev *dev;
	int idx;
	unsigned char data[STINGER_MAX_LENGTH];
	char phys[32];
};
/* …（同文件无关代码省略）… */
	struct input_dev *input_dev;
	int err = -ENOMEM;
  // <<< BUG ANCHOR
	stinger = kmalloc_obj(*stinger);
	input_dev = input_allocate_device();
	if (!stinger || !input_dev)
		goto fail1;
