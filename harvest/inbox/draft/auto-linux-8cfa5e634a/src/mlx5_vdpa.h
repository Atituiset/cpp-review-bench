// AUTO-DRAFT from torvalds/linux PR #741be8d29b7ed4f9410ff8e70589e93b816f150a
	/* list of direct MRs descendants of this indirect mr */
	struct list_head head;
	unsigned long num_directs;
	unsigned long num_klms;  // <<< BUG ANCHOR

	struct vhost_iotlb *iotlb;
