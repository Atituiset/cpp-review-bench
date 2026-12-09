// AUTO-DRAFT from postgres/postgres PR #6f988409231bbaf1c5bf4ae68243ec89a0642773
		return;
	if (IsA(jtnode, RangeTblRef))
	{
		/* No quals to deal with here */
	}
	else if (IsA(jtnode, FromExpr))
	{
