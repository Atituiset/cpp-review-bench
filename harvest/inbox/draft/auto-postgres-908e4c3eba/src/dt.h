// AUTO-DRAFT from postgres/postgres PR #cfd973719ba0a7d7d7679364ab91a5ab4079c402
typedef int32 fsec_t;
/* …（同文件无关代码省略）… */
void		GetCurrentDateTime(struct tm *tm);
int			date2j(int y, int m, int d);
void		TrimTrailingZeros(char *str);
void		dt2time(double jd, int *hour, int *min, int *sec, fsec_t *fsec);  // <<< BUG ANCHOR
int			PGTYPEStimestamp_defmt_scan(char **str, char *fmt, timestamp * d,
										int *year, int *month, int *day,
										int *hour, int *minute, int *second,
