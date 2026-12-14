// AUTO-DRAFT from torvalds/linux PR #c967b865a59c17f94380695f066ed4d6fdc579ad
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#define CGBC_I2C_CMD_STAT	0x48
#define CGBC_I2C_CMD_DATA	0x50
/* …（同文件无关代码省略）… */
#define CGBC_I2C_STAT_BUSY	0x02
/* …（同文件无关代码省略）… */
#define CGBC_I2C_WRITE_MAX_LEN	32
/* …（同文件无关代码省略）… */
#define CGBC_I2C_CMD_HEADER_SIZE	4
#define CGBC_I2C_CMD_SIZE		(CGBC_I2C_CMD_HEADER_SIZE + CGBC_I2C_WRITE_MAX_LEN)
/* …（同文件无关代码省略）… */
enum cgbc_i2c_state {
	CGBC_I2C_STATE_DONE = 0,
	CGBC_I2C_STATE_INIT,
	CGBC_I2C_STATE_START,
	CGBC_I2C_STATE_READ,
	CGBC_I2C_STATE_WRITE,
	CGBC_I2C_STATE_ERROR,
};
/* …（同文件无关代码省略）… */
struct i2c_algo_cgbc_data {
	u8		bus_id;
	unsigned long	read_maxtime_us;
};
/* …（同文件无关代码省略）… */
struct cgbc_i2c_data {
	struct device		*dev;
	struct cgbc_device_data *cgbc;
	struct i2c_adapter      adap;
	struct i2c_msg		*msg;
	int			nmsgs;
	int			pos;
	enum cgbc_i2c_state	state;
};
/* …（同文件无关代码省略）… */
struct cgbc_i2c_transfer {
	u8 bus_id;
	bool start;
	bool stop;
	bool last_ack;
	u8 read;
	u8 write;
	u8 addr;
	u8 data[CGBC_I2C_WRITE_MAX_LEN];
};
/* …（同文件无关代码省略）… */
static int cgbc_i2c_get_status(struct i2c_adapter *adap)
{
	struct i2c_algo_cgbc_data *algo_data = adap->algo_data;
	struct cgbc_i2c_data *i2c = i2c_get_adapdata(adap);
	struct cgbc_device_data *cgbc = i2c->cgbc;
	u8 cmd = CGBC_I2C_CMD_STAT | algo_data->bus_id;
	u8 status;
	int ret;

	ret = cgbc_command(cgbc, &cmd, sizeof(cmd), NULL, 0, &status);
	if (ret)
		return ret;

	return status;
}
/* …（同文件无关代码省略）… */
	struct cgbc_device_data *cgbc = i2c->cgbc;
	struct i2c_msg *msg = i2c->msg;
	u8 cmd[CGBC_I2C_CMD_SIZE];
	int ret, max_len, len, i;
	unsigned int cmd_len;
	u8 cmd_data;

	struct cgbc_i2c_transfer xfer = {
		.bus_id = algo_data->bus_id,
/* …（同文件无关代码省略）… */
		ret = cgbc_command(cgbc, &cmd, cmd_len, NULL, 0, NULL);
		if (ret)
			goto err;
	} else if (i2c->state == CGBC_I2C_STATE_READ) {
		xfer.write = 0;
		xfer.read = len;
/* …（同文件无关代码省略）… */
		if (ret)
			goto err;

		ret = read_poll_timeout(cgbc_i2c_get_status, ret,
					ret != CGBC_I2C_STAT_BUSY, 0,
					2 * algo_data->read_maxtime_us, false, adap);
		if (ret < 0)
			goto err;

		cmd_data = CGBC_I2C_CMD_DATA | algo_data->bus_id;
		ret = cgbc_command(cgbc, &cmd_data, sizeof(cmd_data),
				   msg->buf + i2c->pos, len, NULL);
		if (ret)
			goto err;
	}

	if (len == (msg->len - i2c->pos)) {
