// AUTO-DRAFT from torvalds/linux PR #f6d1bb828be5f391126146200bc99f4b4ad0fee3
				break;
			}
  // <<< BUG ANCHOR
			if (len > BGMAC_RX_ALLOC_SIZE) {
				if (net_ratelimit())
					netdev_err(bgmac->net_dev, "Found oversized packet at slot %d, DMA issue!\n",
						   ring->start);
				put_page(virt_to_head_page(buf));
				bgmac->net_dev->stats.rx_length_errors++;
				bgmac->net_dev->stats.rx_errors++;
