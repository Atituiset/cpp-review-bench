// AUTO-DRAFT from postgres/postgres PR #4bb9d2127824111b7968383cf006cf66e3ef0e87
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
		{"clone", no_argument, NULL, 4},
		{"copy", no_argument, NULL, 5},
		{"copy-file-range", no_argument, NULL, 6},
		{NULL, 0, NULL, 0}
	};

/* …（同文件无关代码省略）… */
			case 6:
				opt.copy_method = COPY_METHOD_COPY_FILE_RANGE;
				break;
			default:
				/* getopt_long already emitted a complaint */
				pg_log_error_hint("Try \"%s --help\" for more information.", progname);
/* …（同文件无关代码省略）… */

	/* Warn about the possibility of compromising the backups, when link mode */
	if (opt.copy_method == COPY_METHOD_LINK)
		pg_log_warning("--link mode was used; any modifications to the output "
					   "directory might destructively modify input directories");

	/* It's a success, so don't remove the output directories. */
/* …（同文件无关代码省略）… */
	printf(_("  %s [OPTION]... DIRECTORY...\n"), progname);
	printf(_("\nOptions:\n"));
	printf(_("  -d, --debug               generate lots of debugging output\n"));
	printf(_("  -k, --link                link files instead of copying\n"));
	printf(_("  -n, --dry-run             do not actually do anything\n"));
	printf(_("  -N, --no-sync             do not wait for changes to be written safely to disk\n"));
	printf(_("  -o, --output=DIRECTORY    output directory\n"));
	printf(_("  -T, --tablespace-mapping=OLDDIR=NEWDIR\n"
			 "                            relocate tablespace in OLDDIR to NEWDIR\n"));
	printf(_("      --clone               clone (reflink) files instead of copying\n"));
	printf(_("      --copy                copy files (default)\n"));
	printf(_("      --copy-file-range     copy using copy_file_range() system call\n"));
	printf(_("      --manifest-checksums=SHA{224,256,384,512}|CRC32C|NONE\n"
			 "                            use algorithm for manifest checksums\n"));
	printf(_("      --no-manifest         suppress generation of backup manifest\n"));
	printf(_("      --sync-method=METHOD  set method for syncing files to disk\n"));
	printf(_("  -V, --version             output version information, then exit\n"));
	printf(_("  -?, --help                show this help, then exit\n"));
