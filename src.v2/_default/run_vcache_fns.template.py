text = r"""extern "C" LIB_EXPORT
void remap{{nd}}{{tp}}_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<{{nd}}, {{tp}}> \
			(vcache_t<{{tp}}>(*vcachep), grid_t<{{nd}}>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<{{nd}}, {{tp}}> \
			(vcache_t<{{tp}}>(*vcachep), grid_t<{{nd}}>(*gridp));
	}
}
"""

args = {
	"nd"    : [1,2,3],
	"tp"    : ["u16", "f32", "f64"]
}

################################################################################

def generate(args):
	import itertools

	keys, args = [*zip(*args.items())]
	
	for vals in itertools.product(*args):
		yield {key:val for key,val in zip(keys, vals)}
