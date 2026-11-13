#ifndef _API_POISSON_EQ_H
#define _API_POISSON_EQ_H
#include "typedefs.h"
#include "api_backend.hxx"

typedef enum {
	LFDIFF = 0b00'00'00'01,
	RTDIFF = 0b00'00'00'10,
	CNDIFF = 0b00'00'00'11,
} DIFFOP_T;

/* untyped holder */
typedef struct {
	u32  *shape[2];
	f32  *dstep[2];
	u8   *umap[2];
	void *cmap[2];
	void *vmap[2];
} poisson_eq_h;

/* ctor request */
typedef struct {
	req_t shape_req;
	req_t dstep_req;
	req_t umap_req;
	req_t cmap_req;
	req_t vmap_req;
} poisson_eq_req;

using poisson_eq_ctor_t = u32(poisson_eq_h *eqp, poisson_eq_req req);

using poisson_eq_dtor_t = void(poisson_eq_h *eqp);

#endif /* _API_POISSON_EQ_H */
