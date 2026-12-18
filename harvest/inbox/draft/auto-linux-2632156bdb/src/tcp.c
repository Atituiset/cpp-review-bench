// AUTO-DRAFT from torvalds/linux PR #165445225ae26ecacad0f43845006d4ac35f57ab
void tcp_mark_push(struct tcp_sock *tp, struct sk_buff *skb)
{
	TCP_SKB_CB(skb)->tcp_flags |= TCPHDR_PSH;
	tp->pushed_seq = tp->write_seq;
}
/* …（同文件无关代码省略）… */
					tcp_mark_push(tp, skb);
					goto new_segment;
				}
				goto do_error;
			}
			copy = err;
