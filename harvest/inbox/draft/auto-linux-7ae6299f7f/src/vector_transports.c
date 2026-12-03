// AUTO-DRAFT from torvalds/linux PR #0810bd27d7bbccb4f579f1fbb1afc98687c4c7c3
#define GSO_ERROR "Incoming GSO frames and GRO disabled on the interface"
/* …（同文件无关代码省略）… */
				GSO_ERROR
		);
	}
	if ((vheader->flags & VIRTIO_NET_HDR_F_DATA_VALID) > 0)  // <<< BUG ANCHOR
		return 1;

	skb_set_network_header(skb, ETH_HLEN);
	virtio_net_hdr_to_skb(skb, vheader, virtio_legacy_is_little_endian());
	return 0;
