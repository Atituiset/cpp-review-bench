// AUTO-DRAFT from torvalds/linux PR #1e61db4fe7c354e8414e0ea90424301678ab0d41
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#define CDNS_I2C_CR_OFFSET		0x00 /* Control Register, RW */
/* …（同文件无关代码省略）… */
#define CDNS_I2C_CR_CLR_FIFO		BIT(6)
/* …（同文件无关代码省略）… */
#define CDNS_I2C_IXR_RX_UNF		BIT(7)
#define CDNS_I2C_IXR_TX_OVF		BIT(6)
/* …（同文件无关代码省略）… */
#define cdns_i2c_writereg(val, offset) writel_relaxed(val, id->membase + offset)
/* …（同文件无关代码省略）… */
			  CDNS_I2C_IXR_RX_UNF | CDNS_I2C_IXR_TX_OVF)) {
		id->slave_state = CDNS_I2C_SLAVE_STATE_IDLE;
		i2c_slave_event(id->slave, I2C_SLAVE_STOP, NULL);
		cdns_i2c_writereg(CDNS_I2C_CR_CLR_FIFO, CDNS_I2C_CR_OFFSET);
	}

	return IRQ_HANDLED;
