#ifndef _RB_SEQ_H
#define _RB_SEQ_H
#include "typedefs.h"

/*******************************************************************************
 * (2^nd * (nd+1))-length bit-mask to loop over the array in a red/black order
 ******************************************************************************/
inline
consteval u32 rb_seq (u32 nd) {
	u32 seq{0u};

	for (u32 i{0u}; i < (1u << nd); i++) {
		u32 is_odd = 0;
		for (u32 j{0u}; j < nd; j++) {
			is_odd += (i >> j) & 1u;
		}
		is_odd = is_odd%2;

		u32 shift = (nd + 1) * (i/2) + is_odd * (nd+1) * (1u << (nd-1));
		u32 value = (1u << nd) | i;

		seq = seq | (value << shift);
	}

	return seq;
}

#endif /* _RB_SEQ_H */
