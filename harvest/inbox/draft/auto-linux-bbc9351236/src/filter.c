// AUTO-DRAFT from torvalds/linux PR #90224f13bdc7046a0ae1ead05253bc096c13ef10
			/* It was in the removed bytes or before skb->data. */
			skb_set_transport_header(skb, off);
		}
		/* Do not leave the inner transport header in front of @off. */
		if (skb->encapsulation &&
		    skb_inner_transport_offset(skb) < (int)off)  // <<< BUG ANCHOR
			skb_set_inner_transport_header(skb, off);
	}
