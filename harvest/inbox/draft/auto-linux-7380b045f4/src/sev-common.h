// AUTO-DRAFT from torvalds/linux PR #55b53566aca7ffffa2b0447ffc02e6b1dabca634
#define GHCB_DATA_LOW			12
#define GHCB_MSR_INFO_MASK		(BIT_ULL(GHCB_DATA_LOW) - 1)
/* …（同文件无关代码省略）… */
#define GHCB_TERM_SECURE_TSC		10	/* Secure TSC initialization failed */
#define GHCB_TERM_SVSM_CA_REMAP_FAIL	11	/* SVSM is present but CA could not be remapped */
#define GHCB_TERM_SAVIC_FAIL		12	/* Secure AVIC-specific failure */

#define GHCB_RESP_CODE(v)		((v) & GHCB_MSR_INFO_MASK)
