// AUTO-DRAFT from torvalds/linux PR #0fbf78feb38a18c9eb49f67ad3d3095d11c46295
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
  // <<< BUG ANCHOR
		data_length += le16_to_cpu(pSMBr->DataLength);
		*nbytes = data_length;

		/*check that DataLength would not go beyond end of SMB */
		if ((data_length > CIFSMaxBufSize)
				|| (data_length > count)) {
/* …（同文件无关代码省略）… */
			rc = smb_EIO2(smb_eio_trace_read_overlarge,
				      data_length, count);
			*nbytes = 0;
		} else if (data_offset < sizeof(*pSMBr) ||
			   (size_t)data_offset + data_length > rsp_iov.iov_len) {
			/* check that the data lies within the received response */
			cifs_dbg(FYI, "%s: bad data offset %u length %u for response of %zu\n",
				 __func__, data_offset, data_length, rsp_iov.iov_len);
