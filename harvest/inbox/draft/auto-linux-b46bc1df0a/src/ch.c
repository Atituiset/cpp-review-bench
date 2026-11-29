// AUTO-DRAFT from torvalds/linux PR #4f069ab1ec243e6b60dc438772905855c60774e8
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#define CH_TYPES        8
/* …（同文件无关代码省略）… */
typedef struct {
	struct kref         ref;
	struct list_head    list;
	int                 minor;
	char                name[8];
	struct scsi_device  *device;
	u_int               firsts[CH_TYPES];
	u_int               counts[CH_TYPES];
	u_int		    voltags;
	struct mutex	    lock;
} scsi_changer;
/* …（同文件无关代码省略）… */
static void ch_destroy(struct kref *ref)
{
	scsi_changer *ch = container_of(ref, scsi_changer, ref);

	ch->device = NULL;
	kfree(ch);
}
/* …（同文件无关代码省略）… */
	scsi_changer *ch = dev_get_drvdata(dev);

	spin_lock(&ch_index_lock);
	idr_remove(&ch_index_idr, ch->minor);
	dev_set_drvdata(dev, NULL);
	spin_unlock(&ch_index_lock);

	device_destroy(&ch_sysfs_class, MKDEV(SCSI_CHANGER_MAJOR, ch->minor));
	scsi_device_put(ch->device);
	kref_put(&ch->ref, ch_destroy);
}
