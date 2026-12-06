// AUTO-DRAFT from sqlite/sqlite PR #b891cbb0cc9f5f955aaeeb9c44b96b2fab27ff54
#define VEC1_PQ_CODEBOOK_SZ 256
/* …（同文件无关代码省略）… */
    }
  }else if( nCodebook>0 ){
    pMod->nCodeElem = (pMod->hdr.nElem + nCodebook-1)/nCodebook;
    pMod->aModel = (float*)pCsr;
    pCsr += (nCodebook*pMod->nCodeElem*VEC1_PQ_CODEBOOK_SZ * sizeof_f32);
  }
