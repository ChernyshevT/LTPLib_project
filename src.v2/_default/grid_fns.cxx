#include "typedefs.h"
#include "api_backend.hxx"
#include "api_grid.hxx"
#include "common/grids.hxx"

extern "C" LIB_EXPORT
u32 grid_ctor (grid_h *objp, grid_req req) {
	objp->flags = req.flags;
	objp->nsize = req.nsize;
	u32 errc = malloc_list({
		{(void**)(&objp->stepinfo), req.stepinfo_req},
		{(void**)(&objp->axesinfo), req.axesinfo_req},
		{(void**)(&objp->nodeinfo), req.nodeinfo_req},
		{(void**)(&objp->locator),  req.locator_req},
		{(void**)(&objp->mainfo),   req.mainfo_req},
		{(void**)(&objp->madata),   req.madata_req},
	});
	return errc;
}

extern "C" LIB_EXPORT
void grid_dtor (grid_h *objp) {
	free_list({
		(void**)(&objp->stepinfo),
		(void**)(&objp->axesinfo),
		(void**)(&objp->nodeinfo),
		(void**)(&objp->locator),
		(void**)(&objp->mainfo),
		(void**)(&objp->madata),
	});
}

