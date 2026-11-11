#ifndef _API_VCACHE_H
#define _API_VCACHE_H
#include "typedefs.h"
#include "api_backend.hxx"
#include "api_grid.hxx"



typedef enum {
	TILES,
	NDBUFF,
} REMAP_MODE;


typedef struct {
/* value cache */

	/* tile's data position */
	u64  *vshift;
	/* tiles data + numpy buffer */ 
	void *vdata[3];
	
	/* vector's size */
	u32 vsize;
	/* guard cells (order) */
	u32 guard;
	
} vcache_h;

typedef struct {
	req_t vshift_req;
	req_t data_req;
	req_t buff_req;
	
	u32   vsize;
	u32   guard;
} vcache_req;

using vcache_ctor_t = u32 \
(vcache_h *, vcache_req);

using vcache_dtor_t = void \
(vcache_h *);

using remap_fn_t = void \
(vcache_h *, const grid_h *, REMAP_MODE mode);

#endif /* _API_VCACHE_H */ 
