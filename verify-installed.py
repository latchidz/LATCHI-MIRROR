#!/usr/bin/env python3
"""Offline integrity audit of a fresh installation or extracted installer payload.
Never executes untrusted phone commands; permits only generated Uninstall.exe
and optionally a caller-owned test sentinel as extras. Actual installer/Windows
execution belongs to verify-windows.ps1, whose separate receipt names its hash.
"""
from pathlib import Path
import argparse,json,hashlib,subprocess
p=argparse.ArgumentParser(description=__doc__);p.add_argument('app',type=Path);p.add_argument('--report',type=Path,required=True);a=p.parse_args()
app=a.app.resolve()
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
m=json.loads((app/'MANIFEST.json').read_text());assert m['version']=='1.1.0'
expected={}
for line in (app/'SHA256SUMS.txt').read_text().splitlines():
 h,n=line.split('  ',1);q=Path(n);assert not q.is_absolute() and '..' not in q.parts and '\\' not in n and n not in expected;expected[n]=h
actual={str(f.relative_to(app)).replace('\\','/'):f for f in app.rglob('*') if f.is_file()}
assert set(actual)-set(expected)-{'SHA256SUMS.txt','Uninstall.exe','preserve-user-test.txt'}==set(),'Unexpected installed files'
for n,h in expected.items():assert n in actual and sha(actual[n])==h,'Hash mismatch '+n
source={n[7:]:sha(f) for n,f in actual.items() if n.startswith('source/')};assert source==m['source_files']
for n,h in {**m['original_runtime_files'],**m['application_binaries']}.items():assert sha(app/n)==h
cmd=subprocess.run(['python',str(app/'source/verify-upstream.py')],capture_output=True,text=True,timeout=30);assert cmd.returncode==0,cmd.stdout+cmd.stderr
report={'version':'1.1.0','source_commit':m['source_commit'],'files_hashed':len(expected),'source_files_verified':len(source),'official_runtime_files_verified':len(m['original_runtime_files']),'integrity':'PASS','physical_hardware_tested':False}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
