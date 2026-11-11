#ifndef _GRIDS_H
#define _GRIDS_H
#include "typedefs.h"
#include "api_grid.hxx"
#include <stdio.h>

/* grid_h (_ltplib) -> grid_t (backend) -> node_t */

template <u8 nd>
struct node_t {
	
	u32  shift[nd];
	u32  shape[nd];
	
	f32  dstep[nd];
	f32  edgel[nd];
	f32  edger[nd];
	f32  facel[nd];
	f32  facer[nd];
	f32  sdist[nd];
	
	u8  *mask;

	/**********************************************/
	template<u8 m=nd>
	inline u8 find_idir (f32 pt[], f32 sh[]) const {
		if constexpr (m==0) {
			return 0;
		} else {
			
			constexpr u8
				a = (m>1 ? (m>2 ? 18 : 6) : 2),
				b = (m>1 ? (m>2 ?  9 : 3) : 1),
				i = m-1;
			
			u8 idir = find_idir<m-1>(pt, sh);

			if        (pt[i] >= edger[i]) {
				if      (pt[i] >= facer[i]) {
					pt[i] -= sdist[i];
					if (sh) sh[i] -= sdist[i];
				} idir  += a;
			} else if (pt[i] <  edgel[i]) {
				if      (pt[i] <  facel[i]) {
					pt[i] += sdist[i];
					/* check for overflow */
					if    (pt[i] <  facer[i]) {
						if (sh) sh[i] += sdist[i];
						idir  += b;
					} else {
					/* fix overflow */
						pt[i]  = facel[i];
					}
				} else {
					idir  += b;
				}
			}
			return idir;
		}
	}
	
	/**********************************/
	inline u8 check_mask (u32 ptidx[]) {
		if (mask) [[unlikely]] {
			u32 k{0}, m{1};
			for (u8 i{1}; i <= nd; m *= shape[nd-i], ++i) {
				k += ptidx[nd-i] * m;
			}
			return mask[k];
		} else [[likely]] {
			return 0;
		}
	}
};

/******************************************************************************/
template<u8 nd, u8 md=(nd>1?(nd>2?27:9):3)-1 >
struct grid_t : public grid_h {
	
	f32  dstep[nd];
	u32  shape[nd];
	f32 *edges[nd];
	u32 *axes[nd];
	
	/* ctor */
	inline
	grid_t(const grid_h& src): grid_h{src} {
		for (u32 i{0}, shift{nd}; i<nd; ++i) {
			dstep[i] = stepinfo[i];
			edges[i] = stepinfo + shift;
			shape[i] = axesinfo[i] - 1;
			axes[i]  = axesinfo + shift;
			shift   += axesinfo[i];
		}
	};

	inline
	u32 map (u32 k, u32 ax) const {
		return nodeinfo[k*(nd+md) + ax];
	}
	inline
	u32 lnk (u32 k, u32 idir) const {
		return nodeinfo[k*(nd+md) + nd+idir-1];
	}
	
	/* locate node to inject in */
	template<u8 i=nd-1>
	inline
	u32 find_node (f32 pos[], u32 sh=1, u32 k=0) const {
		u32 j0{0}, j1{shape[i]+1}, jm;
		while (j0 < j1) {
			jm = (j0 + j1)/2;
			if (edges[i][jm] <= pos[i]) {
				j0 = jm+1;
			} else {
				j1 = jm;
			}
		}
		if constexpr (i > 0) {
			return find_node<i-1>(pos, sh*(shape[i]+2), k + j0*sh);
		} else {
			return locator[k + j0*sh];
		}
	}

	/****************************************************************************/
	node_t<nd> operator [] (u32 id) const {
		node_t<nd> node;
		for (u32 i{0}, j, n; i<nd; ++i) {
			j = map(id, i);
			n = shape[i];
			
			node.dstep[i] = dstep[i];
			node.shift[i] = axes[i][j];
			node.shape[i] = axes[i][j+1] - axes[i][j];
			node.facel[i] = edges[i][0];
			node.edgel[i] = edges[i][j];
			node.edger[i] = edges[i][j+1];
			node.facel[i] = edges[i][n];
			node.sdist[i] = node.facer[i] - node.facel[i];
		}
		node.mask = (mainfo[id] ? madata+mainfo[id]-1 : nullptr);

		return node;
	}
	
};
#endif /* _GRIDS_H */
