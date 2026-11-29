// AUTO-DRAFT from torvalds/linux PR #f93eb7cfc4bfa5d46340f360873726e3e77f2365
{  // <<< BUG ANCHOR
	if (down_interruptible(&efivars_lock))
		return -EINTR;
	if (!__efivars->ops) {
		up(&efivars_lock);
		return -ENODEV;
	}
/* …（同文件无关代码省略）… */
{
	if (down_trylock(&efivars_lock))
		 return -EBUSY;
	if (!__efivars->ops) {
		up(&efivars_lock);
		return -ENODEV;
	}
