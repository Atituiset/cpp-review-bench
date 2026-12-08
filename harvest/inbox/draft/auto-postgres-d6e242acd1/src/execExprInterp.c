// AUTO-DRAFT from postgres/postgres PR #1badb997dd37fde56b07138ac4f9479978a3c2d9
	/* could potentially be nested, so make sure there's enough stack */
	check_stack_depth();

	*op->resvalue = ExecSubPlan(sstate, econtext, op->resnull);
}
