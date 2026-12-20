// AUTO-DRAFT from postgres/postgres PR #f413d3eb2a31815536924a1f1bb5d2171b407500
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

			/* Permission-denied failures */
		case EPERM:				/* Not super-user */
		case EACCES:			/* Permission denied */
#ifdef EROFS
		case EROFS:				/* Read only file system */
#endif
			edata->sqlerrcode = ERRCODE_INSUFFICIENT_PRIVILEGE;
			break;

/* …（同文件无关代码省略）… */
			/* Wrong object type or state */
		case ENOTDIR:			/* Not a directory */
		case EISDIR:			/* Is a directory */
#if defined(ENOTEMPTY) && (ENOTEMPTY != EEXIST) /* same code on AIX */
		case ENOTEMPTY:			/* Directory not empty */
#endif
			edata->sqlerrcode = ERRCODE_WRONG_OBJECT_TYPE;
/* …（同文件无关代码省略）… */
#elif defined(_MSC_VER)
	{
		void	   *frames[100];
		int			nframes;
		char		buffer[sizeof(SYMBOL_INFOW) + MAX_SYM_NAME * sizeof(wchar_t)];
		PSYMBOL_INFOW psymbol;

		/*
		 * This is arranged so that we don't retry if we happen to fail to
		 * initialize state on the first attempt in any one process.
		 */
		if (!backtrace_symbols_initialized)
		{
			backtrace_symbols_initialized = true;

			if (DuplicateHandle(GetCurrentProcess(),
								GetCurrentProcess(),
								GetCurrentProcess(),
								&backtrace_process,
								0,
								FALSE,
								DUPLICATE_SAME_ACCESS) == 0)
			{
				appendStringInfo(&errtrace,
								 "could not get process handle for backtrace: error code %lu",
								 GetLastError());
				edata->backtrace = errtrace.data;
				return;
			}

			SymSetOptions(SYMOPT_DEFERRED_LOADS |
						  SYMOPT_FAIL_CRITICAL_ERRORS |
						  SYMOPT_LOAD_LINES |
						  SYMOPT_UNDNAME);

			if (!SymInitialize(backtrace_process, NULL, TRUE))
			{
				CloseHandle(backtrace_process);
				backtrace_process = NULL;
				appendStringInfo(&errtrace,
								 "could not initialize symbol handler: error code %lu",
								 GetLastError());
				edata->backtrace = errtrace.data;
				return;
			}

			on_proc_exit(backtrace_cleanup, 0);
		}

		if (backtrace_process == NULL)
			return;

		nframes = CaptureStackBackTrace(num_skip, lengthof(frames), frames, NULL);

		if (nframes == 0)
		{
			appendStringInfoString(&errtrace, "zero stack frames captured");
			edata->backtrace = errtrace.data;
			return;
		}

		psymbol = (PSYMBOL_INFOW) buffer;
		psymbol->MaxNameLen = MAX_SYM_NAME;
		psymbol->SizeOfStruct = sizeof(SYMBOL_INFOW);

		for (int i = 0; i < nframes; i++)
		{
			DWORD64		address = (DWORD64) frames[i];
			DWORD64		displacement = 0;
			BOOL		sym_result;

			sym_result = SymFromAddrW(backtrace_process,
									  address,
									  &displacement,
									  psymbol);
			if (sym_result == TRUE)
			{
				char		symbol_name[MAX_SYM_NAME];
				size_t		result;

				/*
				 * Convert symbol name from UTF-16 to database encoding using
				 * wchar2char(), which handles both UTF-8 and non-UTF-8
				 * databases correctly on Windows.
				 */
				result = wchar2char(symbol_name, (const wchar_t *) psymbol->Name,
									sizeof(symbol_name), NULL);

				if (result == (size_t) -1 || result == sizeof(symbol_name))
				{
					/* Conversion failed, use address only */
					appendStringInfo(&errtrace,
									 "\n[0x%llx]",
									 (unsigned long long) address);
				}
				else
				{
					IMAGEHLP_LINEW64 line;
					DWORD		line_displacement = 0;
					char		filename[MAX_PATH];

					line.SizeOfStruct = sizeof(IMAGEHLP_LINEW64);

					/* Start with the common part: symbol+offset [address] */
					appendStringInfo(&errtrace,
									 "\n%s+0x%llx [0x%llx]",
									 symbol_name,
									 (unsigned long long) displacement,
									 (unsigned long long) address);

					/* Try to append line info if available */
					if (SymGetLineFromAddrW64(backtrace_process,
											  address,
											  &line_displacement,
											  &line))
					{
						result = wchar2char(filename, (const wchar_t *) line.FileName,
											sizeof(filename), NULL);

						if (result != (size_t) -1 && result != sizeof(filename))
						{
							appendStringInfo(&errtrace,
											 " [%s:%lu]",
											 filename,
											 (unsigned long) line.LineNumber);
						}
					}
				}
			}
			else
			{
				appendStringInfo(&errtrace,
								 "\n[0x%llx] (symbol lookup failed: error code %lu)",
								 (unsigned long long) address,
								 GetLastError());
			}
		}
	}
/* …（同文件无关代码省略）… */
pg_attribute_unused()
static void
backtrace_cleanup(int code, Datum arg)
{
#ifdef _MSC_VER
	/*
	 * Currently only used to clean up after SymInitialize.  We shouldn't ever
	 * be called if backtrace_process is NULL, but better be safe.
	 */
	if (backtrace_process)
	{
		SymCleanup(backtrace_process);
		backtrace_process = NULL;
	}
#endif
}
