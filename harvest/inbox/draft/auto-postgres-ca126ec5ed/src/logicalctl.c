// AUTO-DRAFT from postgres/postgres PR #c9f03305f3be7b9fad22332d985b6f99585691fe
/*
 * Struct for controlling the logical decoding status.
 *
 * This struct is protected by LogicalDecodingControlLock.
 */
typedef struct LogicalDecodingCtlData
{
/* …（同文件无关代码省略）… */
	return enabled;
}

/*
 * Return the end LSN of the last XLOG_LOGICAL_DECODING_STATUS_CHANGE record
 * that enabled logical decoding during recovery, or InvalidXLogRecPtr if
