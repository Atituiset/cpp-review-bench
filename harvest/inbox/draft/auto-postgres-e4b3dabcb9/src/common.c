// AUTO-DRAFT from postgres/postgres PR #a176886ac10cf1309e532a0429000635b26ee9bd
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
			break;
		}

		/* Set up to let SIGINT cancel waiting for input */
		prompt_ctx.jmpbuf = sigint_interrupt_jmp;
		prompt_ctx.enabled = &sigint_interrupt_enabled;
		prompt_ctx.canceled = false;

		pg_free(line);
		line = gets_interactive(prompt, NULL, COMPLETE_DISABLE, &prompt_ctx);

		/*
		 * If the prompt was canceled with Ctrl-C (SIGINT), bail out.
