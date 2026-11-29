// AUTO-DRAFT from sqlite/sqlite PR #700a49eab339721e737405e326101114435e8fe8
      break;
    }
  }
  if( p->spec.eEsc==QRF_Auto ){
    if( p->spec.eText==QRF_TEXT_Csv ){
      p->spec.eEsc = QRF_ESC_Off;
