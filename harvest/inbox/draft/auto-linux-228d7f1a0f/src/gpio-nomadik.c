// AUTO-DRAFT from torvalds/linux PR #6320ee84a35854bb5d2af67975857ffad33b4b23
		[NMK_GPIO_ALT_C + 4]	= "altC4",
	};
  // <<< BUG ANCHOR
	char *label = gpiochip_dup_line_label(chip, offset);
	if (IS_ERR(label))
		return;
