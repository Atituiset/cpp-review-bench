// AUTO-DRAFT from postgres/postgres PR #4c6dcb9dcc8257be784530cf70ce6decdfdf6966
  // <<< BUG ANCHOR
	if (!*place)
	{							/* update scanning pointer */
		char	  **args = (char **) argv;

retry:
