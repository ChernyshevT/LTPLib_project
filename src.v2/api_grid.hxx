#ifndef _API_GRID_H
#define _API_GRID_H
#include "typedefs.h"
#include "api_backend.hxx"

#define CHECK_FLAGS(value, flags)    (((value) & (flags)) == (flags))
#define CHECK_BIT(var, pos)          (((var)>>(pos))&1u)

enum AXIS_FLAG : u8 {
	CYLINDER = 0x1,
	LOOPX    = 0x2,
	LOOPY    = 0x4,
	LOOPZ    = 0x8,
};

/* untyped holder */
typedef struct {
	u32  flags;
	u32  nsize;
	f32  *stepinfo;
	u32  *axesinfo; // [mx, x-axis..., my, y-axis..., mz, z-axis...]
	u32  *nodeinfo; // [#{x_pos, y_pos, z_pos, dirs...}, ...] {nd+nd^2}
	u32  *locator;     // [mx+2, my+2, mz+2]
	u64  *mainfo;   // [n_nodes+1]
	u8   *madata;   // [node_size * n_nodes]
} grid_h;

/* ctor request */
typedef struct {
	u32   flags;
	u32   nsize;
	req_t stepinfo_req;
	req_t axesinfo_req;
	req_t nodeinfo_req;
	req_t locator_req;
	req_t mainfo_req;
	req_t madata_req;
} grid_req;

using grid_ctor_t = u32(grid_h *gridp, grid_req req);

using grid_dtor_t = void(grid_h *gridp);

#endif /* _API_GRID_H */
