// AUTO-DRAFT from torvalds/linux PR #90ae4042bd9f35a9098d14b1a12a43df9b326e2b
	struct rtable *rt;
	struct flowi fl;
	struct flowi4 *fl4 = &fl.u.ip4;
#ifdef CONFIG_AF_RXRPC_IPV6
	struct flowi6 *fl6 = &fl.u.ip6;
#endif
/* …（同文件无关代码省略）… */
			return;
		}
		dst = &rt->dst;
		break;
  // <<< BUG ANCHOR
#ifdef CONFIG_AF_RXRPC_IPV6
/* …（同文件无关代码省略）… */
			_leave(" [route err %d]", dst->error);
			return;
		}
		break;
#endif

	default:
		BUG();
	}

	peer->if_mtu = dst_mtu(dst);
	peer->hdrsize += dst->header_len + dst->trailer_len;
	peer->tx_seg_max = dst->dev->gso_max_segs;
	dst_release(dst);
