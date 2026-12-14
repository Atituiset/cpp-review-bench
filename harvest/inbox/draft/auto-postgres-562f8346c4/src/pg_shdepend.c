// AUTO-DRAFT from postgres/postgres PR #e76e0864eccfe5afd78d3bf1de1a372d3d92db0a
					 */
					if (sdepForm->classid != AuthMemRelationId)
					{
						/*
						 * Lock tablespaces before updating their catalog
						 * tuple.
