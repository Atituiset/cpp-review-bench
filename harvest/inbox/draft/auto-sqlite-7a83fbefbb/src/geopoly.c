// AUTO-DRAFT from sqlite/sqlite PR #ae381e0ed066a8accb30f457cb8a4a4080a48718
    j = 1;
    c = z[j];
  }
  if( c=='0' && z[j+1]>='0' && z[j+1]<='9' ) return 0;
  for(;; j++){
    c = z[j];
