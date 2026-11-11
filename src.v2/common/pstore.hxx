#ifndef _PSTORE_H
#define _PSTORE_H
#include "typedefs.h"
#include "api_pstore.hxx"
#include <stdio.h>

/* pstore_h (_ltplib) -> pstore_t (backend) -> pool_t */

template <u8 nd, bool on_gpu=false>
struct pool_t {
	u32  vsize;
	u32  npmax;
	/* storage view */
	f32 *parts;
	u32 *index;
	u32 *flags;
	
	inline
	f32& operator () (u32 pos, u32 j) {
		if constexpr (on_gpu) {
			return parts[pos + npmax*j];
		} else {
			return parts[pos*vsize + j];
		}
	}
	
	inline
	u32 buffer_pos(u32 nadd) const {
		u32 j1 = npmax - nadd;
		return (j1 >= index[0]) ? j1 : 0;
	}
	
};

template <u8 nd, bool on_gpu=false, u8 md=(nd>1?(nd>2?27:9):3)+1>
struct pstore_t : pstore_h {

	/* ctor */
	inline
	pstore_t (const pstore_h &src) : pstore_h{src} {
	}
	
	inline
	pool_t<nd, on_gpu> operator [] (u32 k) const {
		return {
			.vsize = vsize,
			.npmax = (u32)(pshift[k+1]-pshift[k]),
			.parts = &pparts[k * vsize * (pshift[k+1]-pshift[k])],
			.index = &pindex[k * md],
			.flags = &pflags[k * (pshift[k+1]-pshift[k])],
		};
	}

};


#endif /* _PSTORE_H */
