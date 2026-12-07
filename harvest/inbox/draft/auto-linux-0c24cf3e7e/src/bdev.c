// AUTO-DRAFT from torvalds/linux PR #96a5c140c94b2ffddc7396ad04190161c6caa87a
void blkdev_put_no_open(struct block_device *bdev)
{
	put_device(&bdev->bd_device);
}
/* …（同文件无关代码省略）… */
			0);
	}
  // <<< BUG ANCHOR
	stat->blksize = bdev_io_min(bdev);

	blkdev_put_no_open(bdev);
}
