// AUTO-DRAFT from postgres/postgres PR #3c777324f92608283dad62b9633bfea64bb415ea
#include <sys/stat.h>

#ifdef WIN32
#include "pthread-win32.h"
#else
#include <pthread.h>
#endif
