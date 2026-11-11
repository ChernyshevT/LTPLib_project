#pragma once
#include "typedefs.h"

#define ALL_FLAGS(mask, flags)          (((mask)&(flags)) == (flags))
#define ANY_FLAG(mask, flags)           ((mask) & (flags))

/* energy-grid quality */
enum CSX_QUALITY {
	LOW    = 1, /* exp base 2 */
	MEDIUM = 2, /* exp base 2^(1/2) */
	HIGH   = 3, /* exp base 2^(1/3) */
	EXTRA  = 4, /* exp base 2^(1/4) */
};

/* collision types */
#define CSTYPE_DEFS \
DEF_CSTYPE(NONE) \
DEF_CSTYPE(ELASTIC) \
DEF_CSTYPE(EXCITATION) \
DEF_CSTYPE(VIBRATIONAL) \
DEF_CSTYPE(ROTATIONAL) \
DEF_CSTYPE(DISSOCIATION) \
DEF_CSTYPE(IONIZATION) \
DEF_CSTYPE(ATTACHMENT) \
/* end macro */

enum CSX_TYPE {
	#define DEF_CSTYPE(memo) memo,
	CSTYPE_DEFS 
	#undef DEF_CSTYPE
};

inline const char *CSX_TYPE_DESCR[] = {
	#define DEF_CSTYPE(memo) #memo,
	CSTYPE_DEFS 
	#undef DEF_CSTYPE
};

struct csection_set_h {
	u32  nsize;
	u32  tsize;
	f32 *table;
	u32 *progs;
};
