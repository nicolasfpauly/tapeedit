from pathlib import Path
import sys,tempfile,subprocess
sys.path.insert(0,'sdk/ext/kennel/tools/kennel')
from test_loader import LoaderTest,BASES
t=LoaderTest()
with tempfile.TemporaryDirectory() as d:
 t.work=Path(d);t.exe=t.work/'load'
 subprocess.run(['clang','-O2','-o',t.exe,'load.c','S/kennel/kn_load.c'],check=True)
 for p in Path('outputs').rglob('*.knl'):
  data=p.read_bytes(); ex=t.exports(data);assert ex
  missing=[x for x in ex if '"'+x+'"' not in Path('S/kennel/kn_exports.c').read_text()]
  assert not missing,missing
  for b in BASES:
   c,e=t.load_c(data,b,ex);assert c,e
   assert t.load_py(data,b,ex)[0]==c
  print('PASS:',p,len(ex),'exports verified. SDK C and reference loaders match at two addresses.')
