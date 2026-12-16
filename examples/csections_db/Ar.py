# database for e+Ar interactions
[
 {"TYPE":"BACKGROUND", "KEY":"Ar",
  "MASSRATE": 1.360e-5},

 ###############################################################################
 # Momentum transfer cross sections for the heavy noble gases
 # doi: 10.1140/epjd/e2014-50166-7
 {"TYPE":"ELASTIC", "REF":r"\cite{mceachran2014}",
  "CSEC":(f"{fpath}/Ar/ELASTIC.txt",
  dict(search="COMMENT: Elastic total cross section.", lineno=1488)),
  "MTCS":(f"{fpath}/Ar/ELASTIC.txt",
  dict(search="COMMENT: Elastic momentum transfer cross section.", lineno=1038)),
 },
 
 ###############################################################################
 # from LokiMC
 {"TYPE":"EXCITATION", "THRESHOLD": 11.548,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3P2), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 11.623,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3P1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 11.723,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3P0), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 11.828,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(1P1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 12.907,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p[1/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.076,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p[5/2]3), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.095,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p[5/2]2), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.153,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p[3/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.172,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p[3/2]2), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.273,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p[1/2]0), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.283,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p'[3/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.302,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p'[3/2]2), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.328,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p'[1/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.48,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4p'[1/2]0), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.84,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d[1/2]0 + 3d[1/2]1), Excitation", exterp=0))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.9,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d[3/2]2), Excitation", exterp=0))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 13.98,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d[7/2]4), Excitation", exterp=0))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.01,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d[7/2]3), Excitation", exterp=0))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.06,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d[5/2]2 + 5s[3/2]2), Excitation", exterp=0))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.09,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d[5/2]3 + 5s[3/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.15,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d[3/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.21,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d'[5/2]2), Excitation", exterp=0))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.23,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d'[5/2or3/2]3or2+5s'[1/2]0or1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.3,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(3d'[3/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.464,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p[1/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.499,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p[5/2]3), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.506,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p[5/2]2), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.525,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p[3/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.529,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p[3/2]2), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.564,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p[1/2]0), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.681,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p'[3/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.687,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p'[1/2]1), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.688,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p'[3/2]2), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.738,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(5p'[1/2]0), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.78,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4d), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.842,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(6s), Excitation", exterp=0.5))
 },
 {"TYPE":"EXCITATION", "THRESHOLD": 14.967,
  "CSEC": (f"{fpath}/Ar/EXCITATION.txt",
  dict(search="E + Ar -> E + Ar(4d'), Excitation", exterp=0.5))
 },
 ###############################################################################
 # from LxCat
 {"TYPE": "IONIZATION","THRESHOLD":15.76, "OPBPARAM":10.0,
  "CSEC": (f"{fpath}/Ar/IONIZATION.txt",
  dict(search="E + Ar -> E + E + Ar+, Ionization"))
 },
]
