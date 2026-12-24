// AUTO-DRAFT from sqlite/sqlite PR #5f0981a0031fdf2d6ce4eaa1899a2802e4e8e3a2
#define LINKVAR(x) { \
    static const int cv_ ## x = SQLITE_ ## x; \
    Tcl_LinkVar(interp, "SQLITE_" #x, (char *)&(cv_ ## x), \
                TCL_LINK_INT | TCL_LINK_READ_ONLY); }
/* …（同文件无关代码省略）… */
  LINKVAR( MAX_SCHEMA );
  LINKVAR( MAX_TRIGGER_STEPS );
  LINKVAR( MAX_RECURSION );

  {
    static const int cv_TEMP_STORE = SQLITE_TEMP_STORE;
