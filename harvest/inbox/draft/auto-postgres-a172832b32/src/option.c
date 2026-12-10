// AUTO-DRAFT from postgres/postgres PR #f6216390ef56ea403b146a1c5b90c50e087d4b69
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
		{"no-statistics", no_argument, NULL, 5},
		{"set-char-signedness", required_argument, NULL, 6},
		{"swap", no_argument, NULL, 7},

		{NULL, 0, NULL, 0}
	};
/* …（同文件无关代码省略）… */
				user_opts.transfer_mode = TRANSFER_MODE_SWAP;
				break;

			default:
				fprintf(stderr, _("Try \"%s --help\" for more information.\n"),
						os_info.progname);
/* …（同文件无关代码省略）… */
	printf(_("  -d, --old-datadir=DATADIR     old cluster data directory\n"));
	printf(_("  -D, --new-datadir=DATADIR     new cluster data directory\n"));
	printf(_("  -j, --jobs=NUM                number of simultaneous processes or threads to use\n"));
	printf(_("  -k, --link                    link instead of copying files to new cluster\n"));
	printf(_("  -N, --no-sync                 do not wait for changes to be written safely to disk\n"));
	printf(_("  -o, --old-options=OPTIONS     old cluster options to pass to the server\n"));
	printf(_("  -O, --new-options=OPTIONS     new cluster options to pass to the server\n"));
/* …（同文件无关代码省略）… */
	printf(_("  -U, --username=NAME           cluster superuser (default \"%s\")\n"), os_info.user);
	printf(_("  -v, --verbose                 enable verbose internal logging\n"));
	printf(_("  -V, --version                 display version information, then exit\n"));
	printf(_("  --clone                       clone instead of copying files to new cluster\n"));
	printf(_("  --copy                        copy files to new cluster (default)\n"));
	printf(_("  --copy-file-range             copy files to new cluster with copy_file_range\n"));
	printf(_("  --no-statistics               do not import statistics from old cluster\n"));
	printf(_("  --set-char-signedness=OPTION  set new cluster char signedness to \"signed\" or\n"
			 "                                \"unsigned\"\n"));
	printf(_("  --swap                        move data directories to new cluster\n"));
	printf(_("  --sync-method=METHOD          set method for syncing files to disk\n"));
	printf(_("  -?, --help                    show this help, then exit\n"));
	printf(_("\n"
			 "Before running pg_upgrade you must:\n"
