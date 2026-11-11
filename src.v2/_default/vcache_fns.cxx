#include <climits>
#include <math.h>
#include <cstring>

#include "typedefs.h"
#include "api_backend.hxx"
#include "api_vcache.hxx"
#include "api_grid.hxx"

#include "common/grids.hxx"
#include "common/vcaches.hxx"
#include "common/rb_seq.hxx"

extern "C" LIB_EXPORT
u32 vcache_ctor (vcache_h *objp, vcache_req req) {
	objp->vsize = req.vsize;
	objp->guard = req.guard;
	u32 errc = malloc_list({
		{(void**)(&objp->vshift),     req.vshift_req},
		{(void**)(&objp->vdata[0]),   req.data_req},
		{(void**)(&objp->vdata[1]),   req.buff_req},
	});
	objp->vdata[2] = nullptr;
	return errc;
}

extern "C" LIB_EXPORT
void vcache_dtor (vcache_h *objp) {
	free_list({
		(void**)(&objp->vshift),
		(void**)(&objp->vdata[0]),
		(void**)(&objp->vdata[1]),
	});
}

/******************************************************************************/

namespace {

//@LISTING{start:loop_over_block}
template<u8 nd, u8 md=0, typename func>
void loop_over_block
(func&& fn, u64 *g_off, u64 *g_pos, u64 *l_off, u64 *l_pos, u64 gk=0, u64 k=0) {
	if constexpr (md<nd) {
		for (u64 i=l_pos[md*2]; i<l_pos[md*2+1]; ++i) {
			loop_over_block<nd, md+1>
			(fn, g_off, g_pos, l_off, l_pos, gk + g_off[md+1]*(i+g_pos[md]), k + l_off[md+1]*i);
		}
	} else {
		fn(gk, k);
	}
}
//@LISTING{end:loop_over_block}

//@LISTING{start:loop_over_edge}
template<u8 nd, u8 md=0, typename func>
void loop_over_edge
(func&& fn, u8 ax, size_t ng, size_t *offst, size_t* shape, size_t *idx) {

	if constexpr (md<nd) {
		for (size_t i{0}, n{(ax != md) ? shape[md] : 1}; i<n; ++i) {
			idx[md] = i;
			loop_over_edge<nd, md+1>(fn, ax, ng, offst, shape, idx);
		}
	} else for (size_t k{0}; k<ng; ++k) {
		size_t j0{0}, j1{0};
		for (size_t i{0}; i<nd; ++i) {
			if (i != ax) {
				j0 += offst[i+1]*idx[i];
				j1 += offst[i+1]*idx[i];
			} else {
				j0 += offst[i+1]*k;
				j1 += offst[i+1]*(shape[i]+k-ng);
			}
		}
		for (size_t i{0}; i<offst[nd]; ++i) {
			fn(j0, j1, i);
		}
	}
}
//@LISTING{end:loop_over_edge}

/* copy buffer values to cache-local tiles */
template<u8 nd, typename tp>
void remap_to_tiles
(vcache_t<tp> vcache, grid_t<nd> grid) {
	
	u64 goffst[nd+1];
	u64 gshape[nd];
	goffst[nd] = vcache.vsize;
	for (u32 i{1}; i <= nd; ++i ) {
		u32 a = grid.axes[nd-i][0];
		u32 b = grid.axes[nd-i][grid.shape[nd-i]];
		gshape[nd-i] = b - a + vcache.guard;
		goffst[nd-i] = goffst[nd-i+1] * gshape[nd-i];
	}
	
	#pragma omp parallel for schedule(static)
	for (u32 k=0; k < grid.nsize; ++k) {
		u64 gshift[nd];
		u64 cshape[nd];
		u64 coffst[nd+1];
		u64 crange[nd*2];
		
		goffst[nd] = coffst[nd] = vcache.vsize;
		for (u32 i{1}; i <= nd; ++i) {
			u32 j = grid.map(k, nd-i);
			u32 a = grid.axes[nd-i][j];
			u32 b = grid.axes[nd-i][j+1];
			
			gshift[nd-i] = a;
			cshape[nd-i] = b - a + vcache.guard;
			coffst[nd-i] = coffst[nd-i+1] * cshape[nd-i];
			crange[(nd-i)*2+0] = 0;
			crange[(nd-i)*2+1] = cshape[nd-i];
		}
		
		tp *gdata = vcache.vdata[1];
		tp *cdata = vcache.vdata[0] + vcache.vshift[k];
		
		auto fn = [&] (u64 gk, u64 ck) {
			for (u32 j{0}; j < coffst[nd]; ++j) {
				cdata[ck + j] = gdata[gk + j];
			}
			
		};
		loop_over_block<nd>(fn, goffst, gshift, coffst, crange);
	}

} /* end remap_to_tiles */

/* gather cache-local values into global buffer */
template<u8 nd, typename tp>
void remap_to_ndbuff
(vcache_t<tp> vcache, grid_t<nd> grid) {
	
	u64 goffst[nd+1];
	u64 gshape[nd];
	goffst[nd] = vcache.vsize;
	for (u32 i{1}; i <= nd; ++i ) {
		u32 a = grid.axes[nd-i][0];
		u32 b = grid.axes[nd-i][grid.shape[nd-i]];
		gshape[nd-i] = b - a + vcache.guard;
		goffst[nd-i] = goffst[nd-i+1] * gshape[nd-i];
	}
	
	tp *gdata = vcache.vdata[1];

	#pragma omp parallel for schedule(static)
	for (u64 k=0; k < goffst[0]; ++k) {
		gdata[k] = 0;
	}
		
	for (u32 seq{rb_seq(nd)}; seq; seq = seq >> (nd + 1)) {
		
		#pragma omp parallel for schedule(static)
		for (u32 k=0; k < grid.nsize; ++k) {
			u64 gshift[nd];
			u64 cshape[nd];
			u64 coffst[nd+1];
			u64 crange[nd*2];
			
			coffst[nd] = vcache.vsize;
			for (u32 i{1}; i <= nd; ++i) {
				u32 j = grid.map(k, nd-i);
				u32 a = grid.axes[nd-i][j];
				u32 b = grid.axes[nd-i][j+1];

				gshift[nd-i] = a;
				cshape[nd-i] = b - a + vcache.guard;
				coffst[nd-i] = coffst[nd-i+1] * cshape[nd-i];
				
				/* red-black order */
				if (1 & (seq >> (nd-i))) {
					crange[(nd-i)*2+0] = 0;
					crange[(nd-i)*2+1] = cshape[nd-i] - vcache.guard;
				} else {
					crange[(nd-i)*2+0] = cshape[nd-i] - vcache.guard;
					crange[(nd-i)*2+1] = cshape[nd-i];
				}
			}
			
			tp *cdata = vcache.vdata[0] + vcache.vshift[k];
			
			auto fn = [&] (u64 gk, u64 ck) {
				for (u32 j{0}; j < vcache.vsize; ++j) {
					gdata[gk + j] += cdata[ck + j];
				}
			};
			loop_over_block<nd>(fn, goffst, gshift, coffst, crange);
		}
	}
	
	auto fn = [&] (size_t j0, size_t j1, size_t i) {
		gdata[j0+i] += gdata[j1+i];
		gdata[j1+i]  = gdata[j0+i];
	};
	for (u32 i{0}; i<nd; ++i) {
		if (CHECK_BIT(grid.flags, i+1)) {
			u64 idx[nd];
			loop_over_edge<nd>(fn, i, vcache.guard, goffst, gshape, idx);
		}
	}
	

} /* end remap_to_ndbuff */

} /* end namespace */

#include "run_vcache_fns.cxx"
