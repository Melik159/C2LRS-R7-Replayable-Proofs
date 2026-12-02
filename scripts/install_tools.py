#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mélik Lemariey
# SPDX-License-Identifier: Apache-2.0
"""Fetch pinned upstream verification tools; no private credentials or SDK."""
from pathlib import Path
import argparse,hashlib,json,os,platform,subprocess,urllib.request,zipfile
R=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--prefix',type=Path,default=R/'.tools');a=p.parse_args();dest=a.prefix.resolve()
if platform.system()!='Linux' or platform.machine() not in ['x86_64','amd64']:raise SystemExit('BLOCKED: pinned binary toolchain requires Linux x86_64')
lock=json.loads((R/'scripts/TOOLCHAIN.json').read_text());dest.mkdir(parents=True,exist_ok=True)
for name,item in lock['downloads'].items():
 archive=dest/item['archive']
 if not archive.exists():
  part=dest/(item['archive']+'.partial')
  print('Downloading',name,item['url'],flush=True)
  with urllib.request.urlopen(item['url'],timeout=120) as src,part.open('wb') as out:
   while block:=src.read(1048576):out.write(block)
  part.rename(archive)
 digest=hashlib.sha256(archive.read_bytes()).hexdigest()
 if digest!=item['sha256']:raise SystemExit('FAIL: archive hash mismatch for '+name)
 target=dest/item['directory']
 if not target.exists():
  if name=='lean':subprocess.run(['tar','--zstd','-xf',str(archive),'-C',str(dest)],check=True)
  else:
   target.mkdir()
   with zipfile.ZipFile(archive) as z:z.extractall(target)
   (target/'release/bin/esbmc').chmod(0o755)
 exe=dest/item['executable'];actual=hashlib.sha256(exe.read_bytes()).hexdigest()
 if actual!=item['binary_sha256']:raise SystemExit('FAIL: executable hash mismatch for '+name)
 print(name,subprocess.check_output([str(exe),'--version'],text=True).strip(),flush=True)
print('Tools installed. Run ./scripts/verify.sh; tool executables are not redistributed in this repository.')
