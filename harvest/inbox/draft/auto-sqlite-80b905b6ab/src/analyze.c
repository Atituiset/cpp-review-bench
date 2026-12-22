// AUTO-DRAFT from sqlite/sqlite PR #7b6da2b6c0e2312a37472fdc648a27ccc6849865
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
  // <<< BUG ANCHOR
  const char *z;

  assert( argc==3 );
  UNUSED_PARAMETER2(NotUsed, argc);

  if( NEVER(argc<3) || argv==0 || argv[0]==0 || argv[2]==0 ){
    return 0;
