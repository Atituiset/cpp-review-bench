// AUTO-DRAFT from torvalds/linux PR #01501348095533e86c662735e2b45e32950f77a6
#define SBI_EXT_CPPC 0x43505043
/* …（同文件无关代码省略）… */
#define SBI_CPPC_READ			0x1
/* …（同文件无关代码省略）… */
#define FFH_CPPC_TYPE(r)		(((r) & GENMASK_ULL(63, 60)) >> 60)
#define FFH_CPPC_SBI_REG(r)		((r) & GENMASK(31, 0))
#define FFH_CPPC_CSR_NUM(r)		((r) & GENMASK(11, 0))
/* …（同文件无关代码省略）… */
#define FFH_CPPC_CSR			0x2
/* …（同文件无关代码省略）… */
struct sbi_cppc_data {
	u64 val;
	u32 reg;
	struct sbiret ret;
};
/* …（同文件无关代码省略）… */
static void sbi_cppc_read(void *read_data)
{
	struct sbi_cppc_data *data = (struct sbi_cppc_data *)read_data;
  // <<< BUG ANCHOR
	data->ret = sbi_ecall(SBI_EXT_CPPC, SBI_CPPC_READ,
			      data->reg);
}
/* …（同文件无关代码省略）… */
static void cppc_ffh_csr_read(void *read_data)
{
	struct sbi_cppc_data *data = (struct sbi_cppc_data *)read_data;

	switch (data->reg) {
	/* Support only TIME CSR for now */
	case CSR_TIME:
		data->ret.value = csr_read(CSR_TIME);
		data->ret.error = 0;
		break;
	default:
		data->ret.error = -EINVAL;
		break;
	}
}
/* …（同文件无关代码省略）… */

		data.reg = FFH_CPPC_SBI_REG(reg->address);

		ret = smp_call_function_single(cpu, sbi_cppc_read, &data, 1);
		if (ret)
			return ret;
		if (data.ret.error)
			return sbi_err_map_linux_errno(data.ret.error);

/* …（同文件无关代码省略）… */
	} else if (FFH_CPPC_TYPE(reg->address) == FFH_CPPC_CSR) {
		data.reg = FFH_CPPC_CSR_NUM(reg->address);

		ret = smp_call_function_single(cpu, cppc_ffh_csr_read, &data, 1);
		if (ret)
			return ret;
		if (data.ret.error)
			return data.ret.error;
