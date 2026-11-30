// AUTO-DRAFT from sqlite/sqlite PR #a41dafb7921f826e0826027011f73c1a029debef
          continue;
        }
        if( z[j]=='e' || z[j]=='E' ){
          if( seen==2 || j==i+n ) return j+1;  // <<< BUG ANCHOR
          if( j==k-1 ) return j+1;
          if( z[j+1]=='+' || z[j+1]=='-' ){
            j++;
