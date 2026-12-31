// AUTO-DRAFT from torvalds/linux PR #f69035c81d74357401522b7e4275fa6d7f482a85
#define KGDB_MAX_THREAD_QUERY 17
/* …（同文件无关代码省略）… */
		 * ptr; 'X' decodes one byte per byte, and kgdb_ebin2mem() bounds
		 * its extra 0x7d-escape reads against buf_end itself.
		 */
		if (ptr >= buf_end)
			return -EINVAL;
  // <<< BUG ANCHOR
		if (binary) {
/* …（同文件无关代码省略）… */

		if (err)
			return err;
		if (CACHE_FLUSH_IS_SAFE)
			flush_icache_range(addr, addr + length);
		return 0;
	}
/* …（同文件无关代码省略）… */
#define BUF_THREAD_ID_SIZE	8
/* …（同文件无关代码省略）… */
static char *pack_threadid(char *pkt, unsigned char *id)
{
	unsigned char *limit;
	int lzero = 1;

	limit = id + (BUF_THREAD_ID_SIZE / 2);
	while (id < limit) {
		if (!lzero || *id != 0) {
			pkt = hex_byte_pack(pkt, *id);
			lzero = 0;
		}
		id++;
	}

	if (lzero)
		pkt = hex_byte_pack(pkt, 0);

	return pkt;
}
/* …（同文件无关代码省略）… */
static void int_to_threadref(unsigned char *id, int value)
{
	put_unaligned_be32(value, id);
}
/* …（同文件无关代码省略）… */
	return 0;
}

/* Handle the 'q' query packets */
static void gdb_cmd_query(struct kgdb_state *ks)
{
/* …（同文件无关代码省略）… */
		i = 0;
		remcom_out_buffer[0] = 'm';
		ptr = remcom_out_buffer + 1;
		if (remcom_in_buffer[1] == 'f') {
			/* Each cpu is a shadow thread */
			for_each_online_cpu(cpu) {
				ks->thr_query = 0;
				int_to_threadref(thref, -cpu - 2);
				ptr = pack_threadid(ptr, thref);
				*(ptr++) = ',';
				i++;
			}
		}

		for_each_process_thread(g, p) {
			if (i >= ks->thr_query && !finished) {
				int_to_threadref(thref, p->pid);
				ptr = pack_threadid(ptr, thref);
				*(ptr++) = ',';
				ks->thr_query++;
				if (ks->thr_query % KGDB_MAX_THREAD_QUERY == 0)
					finished = 1;
			}
			i++;
		}

		*(--ptr) = '\0';
		break;
