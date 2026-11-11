#include "typedefs.h"
#include "api_backend.hxx"
#include "api_pstore.hxx"
#include "api_grid.hxx"
#include "common/grids.hxx"
#include "common/pstore.hxx"
#include <climits>
#include <math.h>

extern "C" LIB_EXPORT
u32 pstore_ctor (pstore_h *objp, pstore_req req) {
	objp->vsize = req.vsize;
	objp->ntags = req.ntags;
	u32 errc = malloc_list({
		{(void**)(&objp->pparts),     req.pparts_req},
		{(void**)(&objp->pshift),     req.pshift_req},
		{(void**)(&objp->pindex),     req.pindex_req},
		{(void**)(&objp->pflags),     req.pflags_req},
		{(void**)(&objp->consts),     req.consts_req},
		{(void**)(&objp->ppcount[0]), req.pcount_req},
	});
	objp->ppcount[1] = nullptr;
	objp->ppbuff[0]  = nullptr;
	objp->ppbuff[1]  = nullptr;
	return errc;
}

extern "C" LIB_EXPORT
void pstore_dtor (pstore_h *objp) {
	free_list({
		(void**)(&objp->pparts),
		(void**)(&objp->pshift),
		(void**)(&objp->pindex),
		(void**)(&objp->pflags),
		(void**)(&objp->consts),
		(void**)(&objp->ppcount[0]),
	});
}

namespace {

template<u8 nd>
using pstore_a = pstore_t<nd, false>;

template<u8 nd>
using grid_a = const grid_t<nd>;

template<u8 nd, u8 md=(nd>1?(nd>2?27:9):3)+1>
void reset_fn (pstore_a<nd> pstore, grid_a<nd> grid) {
	for (u32 k{0}; k < grid.nsize; ++k) {
		pool_t<nd, false> pool{pstore[k]};
		for (u32 i{0}; i < md; ++i) {
			pool.index[i] = (i > 0) * pool.npmax;
		}
	}
}

template<u8 nd>
void count_fn (pstore_a<nd> pstore, grid_a<nd> grid) {
	pstore.ppcount[0][0] = 0;
	for (u32 k{0}; k<grid.nsize; ++k) {
		pool_t<nd, false> pool{pstore[k]};
		pstore.ppcount[0][0] += pool.index[0];
	}
}

template<u8 nd>
u32 inject_fn (pstore_a<nd> pstore, grid_a<nd> grid, u32 tag, input_a inp) {
	u32 errc{0};
	for (u64 j{0}; j < inp.num; ++j) {
		f32 pt[1+nd+3]; 
		u32 flag{0};
		
		pt[0] = WTAG(tag);
		for (u32 i{1}; i<1+nd+3; ++i) {
			pt[i] = inp.pts[i-1 + j*(nd+3)];
			flag = flag | (!isfinite(pt[i])*(1<<i));
		}
		if (flag) {
			errc = errc | ERR_CODE::PTINVALIDVALUE; 
			continue;
		}
		u32 k{grid.find_node(pt+1)};
		if (k == 0) {
			continue;
		}
		pool_t<nd, false> pool{pstore[k-1]};
		if (pool.index[0] >= pool.index[1]) {
			errc = errc | ERR_CODE::PTOVERFLOW;
			continue;
		}
		for (u32 i{0}, j1{pool.index[0]}; i<1+nd+3; ++i) {
			pool(j1, i) = pt[i];
		}
		pool.index[0] += 1;
	}
	return errc;
}

template<u8 nd>
void extract_fn (pstore_a<nd> pstore, grid_a<nd> grid, f32 pts[]) {
	
	/* clean counters */
	for (u32 j{0}; j < pstore.ntags+2; ++j) {
		pstore.ppcount[0][j] = 0;
	}
	
	/* run #1 count particles by their tags */
	for (u32 k{0}; k < grid.nsize; ++k) {
		pool_t<nd, false> pool{pstore[k]};
		for (u32 j{0}; j < pool.index[0]; ++j) {
			pstore.ppcount[0][2 + RTAG(pool(j, 0))] += 1;
		}
	}
	for (u32 j{0}; j < pstore.ntags; ++j ) {
		pstore.ppcount[0][2 + j] += pstore.ppcount[0][1 + j];
	}

	/* run #2 copy particles ordering by their tags */
	for (u32 k{0}; k < grid.nsize; ++k) {
		pool_t<nd, false> pool{pstore[k]};
		for (u32 j{0}; j < pool.index[0]; ++j) {
			f32 pt[1+nd+3];
			for (u32 i{0}; i < 1+nd+3; ++i) {
				pt[i] = pool(j, i);
			}
			u32 t{RTAG(pt[0])+1};
			u64 n{pstore.ppcount[0][t]};
			for (u32 i{0}; i < nd+3; ++i) {
				pts[i + n*(nd+3)] = pt[i+1];
			}
			pstore.ppcount[0][t] += 1;
		}
	}
}

} /* end namespace */ 

#include "run_pstore_fns.cxx"
