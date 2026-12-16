#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import json
import numpy as np
import os, sys

import _ltplib as ltp

from importlib    import import_module
from functools    import reduce
from util.frames  import *
from util.plots   import *
from util.args    import *
from util.loggers import *

import datetime

import calcs


################################################################################
# ~ from io_plots import *

WIMG, HIMG = 12, 5

ms = dict (
	ELASTIC      = "_",
	EXCITATION   = "+", VIBRATIONAL = "|", ROTATIONAL = "o",
	DISSOCIATION = "v", IONIZATION  = "^", ATTACHMENT = "x",
)

################################################################################
def show_rates(cset, j0, **opts):
	
	WPAD = 3.75 if opts.get("enth") else 2.25
	fig, ax = mk_subplots([1.375, WIMG, WPAD], [1.125, HIMG, 0.375], dpi=opts.get("dpi",300))

	ax.set_xscale("symlog"); ax.xaxis.set_minor_locator(MinorSymLogLocator(1))
	ax.set_xlabel(r"energy $\varepsilon$, \si{\electronvolt}")
	ax.set_xlim(0, cset.max_energy)
	
	ax.set_ylabel(r"$\bar{\vartheta} - \tilde{\vartheta}\qty(\varepsilon)$,~\si{\centi\metre^3/\second}")
	ax.tick_params(axis="y", labelrotation=90)

	r0, lines, labels = 0, [], []
	clrs = iter(opts.get("cmap", plt.cm.jet)(np.linspace(0, 1, len(cset))))
	for j, entry in enumerate(cset, j0):
		clr = next(clrs)
		
		x0, r1, xs = entry.enth, entry.rate_max, cset.points
		
		# ~ print(len(cset.points))
		xs = np.asarray\
		     (reduce(lambda a,b : a+[*np.linspace(*b,11)], zip(xs, xs[1:]), []))
		ys = [entry.rate_fn(x+x0) for x in xs]
		
		ax.axhline(r1, ls="--",lw=0.50, c=clr)
		p1 = ax.fill_between(xs+x0, ys, r0, fc=clr, rasterized=True)
		lines  += [p1]
		
		# ~ fn0 = entry.csec_fn
		# ~ if fn1 := entry.mtcs_fn:
			# ~ y1 = [r0 + (entry.rate_fn(x+x0)-r0)*fn1(x+x0)/fn0(x+x0) for x in xs]
		# ~ ax.plot(xs+x0, ys, ".k")
		
		label = f"{j:03d} {str(entry)[:3]}"
		if x0 > 0 and opts.get("enth"):
			label += fr" ({round(x0,3):.3f} eV)"
		labels += [fr"{{\tt {label}}}"]
		
		r0 = r1
	ax.set_ylim(0, r1*1.05)
	make_legend(ax, lines, labels)

	return fig, ax

################################################################################
def show_csects(cset, j0, **opts):
	
	WPAD = 3.75 if opts.get("enth") else 2.25
	fig, ax = mk_subplots([1.375,WIMG, WPAD], [1.125, HIMG, 0.375], dpi=opts.get("dpi",300))
	
	ax.set_xscale("symlog"); ax.xaxis.set_minor_locator(MinorSymLogLocator(1))
	ax.set_xlabel(r"energy $\varepsilon$, \si{\electronvolt}")
	ax.set_xlim(0, cset.max_energy)
	
	ax.set_yscale("log")
	ax.tick_params(axis="y", labelrotation=90)
	ax.set_ylabel(r"$\sigma\qty(\varepsilon)$, \si{\centi\metre^2}")
	
	s0, lines, labels = 0, [], []
	clrs = iter(opts.get("cmap", plt.cm.jet)(np.linspace(0, 1, len(cset))))
	for j, entry in enumerate(cset, j0):
		clr = next(clrs)
		#print(entry)
		x0, xs = entry.enth, cset.points

		xs = np.asarray(reduce(lambda a,b : a+[*np.linspace(*b,11)], zip(xs, xs[1:]), []))
		ys = [entry.csec_fn(x+x0) for x in xs]

		p0 = ax.plot(xs+x0, ys, c=clr, ls="-", lw=0.75)

		if entry.mtcs_fn:
			y1 = [entry.mtcs_fn(x+x0) for x in xs]
			p1 = ax.plot(xs+x0, y1, c=clr, ls="--", lw=0.75)
			lines  += [(p0[0], p1[0])]
		else:
			lines  += [(p0[0],)]

		label = f"{j:03d} {str(entry)[:3]}"
		if entry.mtcs_fn:
			label += "+MT"
		if x0 > 0 and opts.get("enth"):
			label += fr" ({round(x0,3):.3f} eV)"
		labels += [fr"{{\tt {label}}}"]
		s1 = np.nanmax(ys)
		if s1 > s0: s0 = s1
		
	ax.set_ylim(s0*0.95e-5, s0*1.05)
	make_legend(ax, lines, labels)

	return fig, ax


template_BOLSIG = \
"""
$DESCR
$BG
  $PARAM
COMMENT: $COMMENT
COLUMNS: Energy (eV) | Cross section (m2)
"""

def make_table_BOLSIG(cset) -> str:
	lines = ""
	for j, entry in enumerate(cset,1):
		match entry.descr:
				
			case "ATTACHMENT":
				if not entry.products: 
					raise ""
				text = template_BOLSIG \
				.replace("$BG", f"{cset.bglist[0]}") \
				.replace("$DESCR", "ATTACHMENT") \
				.replace("$PARAM", f"{entry.enth:e} / threshold energy")
				
			case "IONIZATION":
				text = template_BOLSIG\
				.replace("$BG", cset.bglist[0]) \
				.replace("$DESCR", "IONIZATION") \
				.replace("$PARAM", f"{entry.enth:e} / threshold energy")
			
			case "ELASTIC":
				text = template_BOLSIG \
				.replace("$BG", cset.bglist[0]) \
				.replace("$DESCR", "ELASTIC") \
				.replace("$PARAM", f"{cset.cffts[1]/2:e} / mass ratio")
			
			case _:
				text = template_BOLSIG \
				.replace("$BG", cset.bglist[0]) \
				.replace("$DESCR", "EXCITATION") \
				.replace("$PARAM", f"{entry.enth:e} / threshold energy")
		
		text = text.replace("$COMMENT", f"CHANNEL#{j:03d}")
		
		xs = cset.points
		fn = entry.mtcs_fn if entry.mtcs_fn else entry.csec_fn
		# ~ print(text)
		lines += f"{text}\n"
		# ~ print("-----------------------------")
		lines += "-----------------------------\n"
		for x,v in map(lambda x: (x+entry.enth, fn(x+entry.enth)), cset.points):
			if v != v:
				break
			# ~ print(f" {x:e} {v*1e-4:e}")
			lines += f" {x:e}\t{v*1e-4:e}\n"
		# ~ print("-----------------------------")
		lines += "-----------------------------\n"
	return lines
		#print(entry.descr)

tab_template = \
"""
SPECIES: e / $BG
PROCESS: e + $BG(gnd) -> $PRODUCTS, $DESCR
PARAM.:  $PARAM
COMMENT: [e + $BG(gnd) -> $PRODUCTS, $DESCR]
COMMENT: $COMMENT
COLUMNS: Energy (eV) | Cross section (m2)
"""

def make_table2(cset) -> str:
	lines = ""
	for j, entry in enumerate(cset,1):
		match entry.descr:
				
			case "ATTACHMENT":
				if not entry.products: 
					raise ""
				text = tab_template \
				.replace("$BG", cset.bglist[0]) \
				.replace("$DESCR", "Attachment") \
				.replace("$PARAM", f"E = {entry.enth:e} eV") \
				.replace("$PRODUCTS", f"{entry.products}")
				
			case "IONIZATION":
				text = tab_template\
				.replace("$BG", cset.bglist[0]) \
				.replace("$DESCR", "Ionization") \
				.replace("$PARAM", f"E = {entry.enth:e} eV")
				if entry.products:
					text = text.replace("$PRODUCTS", f"e + {entry.products}")
				else:
					text = text.replace("$PRODUCTS", f"e + e + {cset.bglist[0]}(+,gnd)")
			
			case "ELASTIC":
				text = tab_template \
				.replace("$BG", cset.bglist[0]) \
				.replace("$DESCR", "Elastic") \
				.replace("$PARAM", f"m/M = {cset.cffts[1]:e}") \
				.replace("$PRODUCTS", f"e + {cset.bglist[0]}(gnd)")
			
			case _:
				text = tab_template\
				.replace("$BG", cset.bglist[0]) \
				.replace("$DESCR", "Excitation") \
				.replace("$PARAM", f"E = {entry.enth:e} eV") \
				.replace("$PRODUCTS", f"e + {cset.bglist[0]}(*)")
		
		text = text.replace("$COMMENT", f"CHANNEL#{j:03d}")
		
		xs = cset.points
		fn = entry.mtcs_fn if entry.mtcs_fn else entry.csec_fn
		# ~ print(text)
		lines += f"{text}\n"
		# ~ print("-----------------------------")
		lines += "-----------------------------\n"
		for x,v in map(lambda x: (x+entry.enth, fn(x+entry.enth)), cset.points):
			if v != v:
				break
			# ~ print(f" {x:e} {v*1e-4:e}")
			lines += f" {x:e} {v*1e-4:e}\n"
		# ~ print("-----------------------------")
		lines += "-----------------------------\n"
	return lines
		#print(entry.descr)

def make_table(cset, fpath):
	
	for j, entry in enumerate(cset, 1):
		x0, xs = entry.enth, cset.points
		#xs = np.asarray(reduce(lambda a,b : a+[*np.linspace(*b,11)], zip(xs, xs[1:]), []))
		
		if fn := entry.csec_fn:
			with open(f"{fpath}_{j:03d}-{entry}.txt", "w") as f:
				logger.info(f"writing \"{f.name}\"")
				for x in xs:
					v = fn(x+x0)
					if v != v:
						break
					else:
						f.write(f"{x+x0:e}\t{v*1e-4:e}\n")
						#print(f"{x+x0:e}\t{v:e}")
	
		if fn := entry.mtcs_fn:
			with open(f"{fpath}_{j:03d}-{entry}-MTCS.txt", "w") as f:
				logger.info(f"writing \"{f.name}\"")
				for x in xs:
					v = fn(x+x0)
					if v != v:
						break
					else:
						f.write(f"{x+x0:e}\t{v*1e-4:e}\n")
						#print(f"{x+x0:e}\t{v:e}")

########################################################################
def main(args):
	
	from calcs import ve
	
	cs_cfg = [
	{ "TYPE":"PARTICLE", "KEY":"e"
	, "ENCFFT": 2.842815e-16}, #CGS (cm/s)² -> eV
	]
	cs_kws = {
	 "max_energy" : args.max_energy,
	 "debug"      : args.debug,
 	 "ptinfo"     : "e",
 	 "bginfo"     : "*",
	 "rescale"    : 1e4, #CGS
	}
	for fname in args.src:
		with open(fname) as f:
			cs_cfg += eval(f.read(), {"fpath":os.path.dirname(fname), **vars(import_module("math"))})
	cset = ltp.csection_set(cs_cfg, **cs_kws)
	
	setup_logging(level="INFO")
	
	###################################
	if args.mode and "BOLSIG" in args.mode:
		lines = make_table_BOLSIG(cset)
		if fpath:=args.table:
			with open(f"{fpath}.table.txt", "w") as f:
				logger.info(f"writing \"{f.name}\"")
				f.write(lines)
		else:
			print(lines)
	###################################
	if args.mode and "tab" in args.mode:
		if fpath:=args.table:
			make_table(cset, fpath)
	
	figs = []
	
	opts = {k:True for k in args.flags}
	if args.mode and "csec" in args.mode:
		fig,_ = show_csects(cset, args.jstart, **opts)
		if fname := args.fname:
			fig.name = f"{fname}-csects"
		figs.append(fig)
	
	if args.mode and "rate" in args.mode:
		fig,_ = show_rates (cset, args.jstart, **opts)
		if fname := args.fname:
			fig.name = f"{fname}-rates"
		figs.append(fig)
	
	if args.mode and "prog" in args.mode:
		print("CFG SEQUENCE:")
		for j,cmd in enumerate(cset.progs):
			print(f"#{j:02d} {cmd}")

	if fname := args.fname:
		for fig in figs:
			save_fig(fig, **opts, fmt=args.fmt, dpi=300)
	
	if args.mode and "show" in args.mode: 
		plt.show()
		
	return 0
################################################################################
args = {
	"--src": {
		"nargs" : "+",
		"type": str,
		"required": 1,
		"help": "path(s) to cross-sections' dataset (.py)"
	},
	"--fname": {
		"type": str,
		"required": False,
		"default": None,
		"help": "template to save the output (default: do not save)"
	},
	"--fmt": {
		"type": str,
		"required": False,
		"default": "png",
		"help": "image format"
	},
	"--table": {
		"type": str,
		"required": False,
		"default": "",
		"help": "save cross-section table",
	},
	"--mode": {
		"nargs" : "+",
		"type": str,
		"required": False,
		"help": "csec rate prog tab lx"
	},
	"--max_energy": {
		"type": float,
		"required": False,
		"default": 1e4,
	},
	"--flags": {
		"nargs" : "+",
		"type": str,
		"required": False,
		"default": [],
	},
	"--jstart": {
		"type": int,
		"required": False,
		"default": 1,
	},
	"--loglevel": {
		"type": str,
		"required": 0,
		"default": "INFO",
		"help": "DEBUG/INFO/WARNING/ERROR"
	},
	"--debug": {
		"action"   : argparse.BooleanOptionalAction,
		"help"     : "prints lookup-table during initialisation"
	},
}
################################################################################
import logging
if __name__ == '__main__':
	import sys
	
	args = parse_args(sys.argv, "args_csections.py")
	
	setup_logging(level=args.loglevel.upper(), root=True)
	logger= logging.getLogger(__name__);
	
	try:
		sys.exit(main(args))
	except KeyboardInterrupt:
		logger.info("manual exit")
		sys.exit(0)
	except Exception as err:
		import colorama
		msg = f"{colorama.Fore.RED+colorama.Style.BRIGHT+colorama.Back.BLACK}{err}{colorama.Style.RESET_ALL}"
		logger.exception(msg)
		sys.exit(1)
