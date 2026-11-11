text = r"""extern "C" LIB_EXPORT
void resetpp{{nd}}_fn (pstore_h *pstorep, const grid_h* gridp) {
	return reset_fn
	(pstore_a<{{nd}}>(*pstorep), grid_a<{{nd}}>(*gridp));
}

extern "C" LIB_EXPORT
void countpp{{nd}}_fn (pstore_h *pstorep, const grid_h* gridp) {
	return count_fn
	(pstore_a<{{nd}}>(*pstorep), grid_a<{{nd}}>(*gridp));
}

extern "C" LIB_EXPORT
u32 injectpp{{nd}}_fn (pstore_h *pstorep, const grid_h* gridp, u32 tag, input_a inp) {
	u32 errc = inject_fn
	(pstore_a<{{nd}}>(*pstorep), grid_a<{{nd}}>(*gridp), tag, inp);
	if (errc) {
		return errc | ERR_CODE::INJECT_ERR;
	} else {
		return ERR_CODE::SUCCESS;
	}
}

extern "C" LIB_EXPORT
void extractpp{{nd}}_fn (pstore_h *pstorep, const grid_h* gridp, f32 pts[]) {
	return extract_fn
	(pstore_a<{{nd}}>(*pstorep), grid_a<{{nd}}>(*gridp), pts);
}
"""

args = {
	"nd"    : [1,2,3],
}

################################################################################

def generate(args):
	import itertools

	keys, args = [*zip(*args.items())]
	
	for vals in itertools.product(*args):
		yield {key:val for key,val in zip(keys, vals)}
