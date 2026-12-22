// AUTO-DRAFT from postgres/postgres PR #bdebf05ab9adaa30df1ef11eddd7c91cef1c7bce

	if (xact_started)
	{
		CommitTransactionCommand();

#ifdef MEMORY_CONTEXT_CHECKING
