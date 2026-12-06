// AUTO-DRAFT from torvalds/linux PR #d14d00a5fea1ee2540be6a2238314b7ba1e41f86
static inline struct fw_node *fw_node(struct list_head *l)
{
	return list_entry(l, struct fw_node, link);
}
/* …（同文件无关代码省略）… */
  // <<< BUG ANCHOR
static void free_fw_node(struct fw_card *card, struct fw_node *node, struct fw_node *parent)
{
	kfree(node);
}

/*
