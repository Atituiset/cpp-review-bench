// AUTO-DRAFT from torvalds/linux PR #a881f0a88e12fc971c84ea699875540ecc3681e0
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
	va_end(args);
}

static int erofs_superblock_csum_verify(struct super_block *sb, void *sbdata)
{
	struct erofs_super_block *dsb = sbdata + EROFS_SUPER_OFFSET;
	u32 len = 1 << EROFS_SB(sb)->blkszbits, crc;

	if (len > EROFS_SUPER_OFFSET)
/* …（同文件无关代码省略）… */
	*lengthp = len;

	for (i = 0; i < len; i += cnt) {
		cnt = min_t(int, sb->s_blocksize - erofs_blkoff(sb, *offset),
			    len - i);
		ptr = erofs_bread(buf, *offset, true);
		if (IS_ERR(ptr)) {
			kfree(buffer);
/* …（同文件无关代码省略）… */
	struct erofs_sb_info *sbi = EROFS_SB(sb);
	struct erofs_buf buf = __EROFS_BUF_INITIALIZER;
	struct erofs_super_block *dsb;
	void *data;
	int ret;

	data = erofs_read_metabuf(&buf, sb, 0, false);
	if (IS_ERR(data)) {
		erofs_err(sb, "cannot read erofs superblock");
		return PTR_ERR(data);
	}

	dsb = (struct erofs_super_block *)(data + EROFS_SUPER_OFFSET);
	ret = -EINVAL;
	if (le32_to_cpu(dsb->magic) != EROFS_SUPER_MAGIC_V1) {
		erofs_err(sb, "cannot find valid erofs superblock");
/* …（同文件无关代码省略）… */
		erofs_err(sb, "blkszbits %u isn't supported", sbi->blkszbits);
		goto out;
	}
	if (dsb->dirblkbits) {
		erofs_err(sb, "dirblkbits %u isn't supported", dsb->dirblkbits);
		goto out;
	}

	sbi->feature_compat = le32_to_cpu(dsb->feature_compat);
	if (erofs_sb_has_sb_chksum(sbi)) {
		ret = erofs_superblock_csum_verify(sb, data);
		if (ret)
			goto out;
	}
/* …（同文件无关代码省略）… */
static void erofs_default_options(struct erofs_sb_info *sbi)
{
#ifdef CONFIG_EROFS_FS_ZIP
	sbi->opt.cache_strategy = EROFS_ZIP_CACHE_READAROUND;
	sbi->sync_decompress = EROFS_SYNC_DECOMPRESS_AUTO;
#endif
	if (IS_ENABLED(CONFIG_EROFS_FS_XATTR))
		set_opt(&sbi->opt, XATTR_USER);
	if (IS_ENABLED(CONFIG_EROFS_FS_POSIX_ACL))
		set_opt(&sbi->opt, POSIX_ACL);
}
/* …（同文件无关代码省略）… */
			clear_opt(&sbi->opt, DIRECT_IO);
		break;
	case Opt_fsoffset:
		sbi->dif0.fsoff = result.uint_64;
		break;
	case Opt_inode_share:
/* …（同文件无关代码省略）… */
			return -EINVAL;
		}
	}
	if (sbi->dif0.fsoff & (sb->s_blocksize - 1))
		return invalfc(fc, "fsoffset %llu is not aligned to block size %lu",
			       sbi->dif0.fsoff, sb->s_blocksize);

	if (test_opt(&sbi->opt, DAX_ALWAYS) && sbi->blkszbits != PAGE_SHIFT) {
		erofs_info(sb, "unsupported blocksize for DAX");
/* …（同文件无关代码省略）… */
	if (test_opt(&sbi->opt, SUPERBLOCK_SHARE))
		return -EBUSY;

	if (new_sbi->domain_id)
		erofs_info(sb, "ignoring reconfiguration for domain_id.");

/* …（同文件无关代码省略）… */

	idr_init(&sbi->devs->tree);
	init_rwsem(&sbi->devs->rwsem);
	erofs_default_options(sbi);
	fc->ops = &erofs_context_ops;
	return 0;
}
