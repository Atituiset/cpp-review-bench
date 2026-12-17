// AUTO-DRAFT from torvalds/linux PR #f44a4fe50d4b32a2724e239ebdfacb150f0159a3
		sys_data->user_arg_is_str = 1;
		break;
#ifdef __NR_kexec_file_load
	/* user arg 4 with size arg at 3 as string */
	case __NR_kexec_file_load:
		sys_data->user_mask = BIT(4);  // <<< BUG ANCHOR
		sys_data->user_arg_size = 3;
		sys_data->user_arg_is_str = 1;
		break;
#endif
