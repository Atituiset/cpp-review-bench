// AUTO-DRAFT from postgres/postgres PR #5a1c1964c6b2f2e774a28f64876998ddaa2556a7
	if (!VARATT_IS_EXTERNAL_ONDISK(attr))
		return;

	/*
	 * Decode the pointer to get the toast relation OID and value ID.  The
	 * vartag tells us everything we need; no lookup of the TOAST table
	 * definition lookup is required.
	 */
	toast_external_info_get(attr, &toast_ext_data);

	/*
