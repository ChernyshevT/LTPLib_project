#ifndef _VCACHES_H
#define _VCACHES_H
#include "typedefs.h"
#include "api_vcache.hxx"
#include <stdio.h>

template<typename tp>
struct vcache_t {
	
	u64 *vshift;
	tp  *vdata[3];
	u32  vsize;
	u32  guard;
	
	vcache_t (const vcache_h &src) {
		vshift = src.vshift;
		for (u32 i{0}; i<3; ++i) {
			vdata[i] = (tp*)src.vdata[i];
		}
		vsize = src.vsize;
		guard = src.guard;
	}
	
	tp* operator [] (u32 k) {
		return vdata[0] + vshift[k];
	}
	
};

#endif /* _VCACHE_H */
