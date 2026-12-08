// AUTO-DRAFT from postgres/postgres PR #1badb997dd37fde56b07138ac4f9479978a3c2d9

	sstate = ExecInitSubPlan(subplan, state->parent);

	/* add SubPlanState nodes to state->parent->subPlan */
	state->parent->subPlan = lappend(state->parent->subPlan,
									 sstate);
