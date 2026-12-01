// AUTO-DRAFT from torvalds/linux PR #1ec0c4729b0d5827e0f1049295333cd07d8bf968
	if (ret)
		goto remove_pd;
  // <<< BUG ANCHOR
	/* let's try to enable OSI. */
	ret = psci_set_osi_mode(use_osi);
	if (ret)
		goto remove_pd;

	pr_info("Initialized CPU PM domain topology using %s mode\n",
		use_osi ? "OSI" : "PC");
