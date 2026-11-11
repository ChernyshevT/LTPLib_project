#ifndef _API_PSTORE_H
#define _API_PSTORE_H
#include "typedefs.h"
#include "api_backend.hxx"
#include "api_grid.hxx"

namespace {
	typedef union {
		f32 v_f32;
		u32 v_u32;
	} union_f32_u32_t;
}

inline u32 RTAG(f32 v) {
	return union_f32_u32_t {.v_f32 = v}.v_u32;
}

inline f32 WTAG(u32 v) {
	return union_f32_u32_t {.v_u32 = v}.v_f32;
}

typedef struct {
	u32  vsize;
	u32  ntags;
	/* main storage */
	u64 *pshift;
	f32 *pparts;
	u32 *pindex;
	u32 *pflags;
	/* e/m rates */
	f32 *consts;
	mutable u64 *ppcount[2];
	mutable f32 *ppbuff[2];
	u32 *queue;
} pstore_h;

typedef struct {
	u32   vsize;
	u32   ntags;
	req_t pshift_req;
	req_t pparts_req;
	req_t pindex_req;
	req_t pflags_req;
	req_t consts_req;
	req_t pcount_req;
} pstore_req;

using pstore_ctor_t = u32\
(pstore_h *, pstore_req);

using pstore_dtor_t = void\
(pstore_h *);

using resetpp_fn_t = void\
(pstore_h *, const grid_h *);

using countpp_fn_t = void\
(const pstore_h *, const grid_h *);

typedef struct {
	const f32 *pts;
	const u64  num;
} input_a;

using injectpp_fn_t = u32\
(pstore_h *, const grid_h *, u32, input_a);

using extractpp_fn_t = void\
(const pstore_h *, const grid_h *, f32 *);

#endif /* _API_PSTORE_H */
