#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Read only selected blobs from an existing local Git commit; no build or network."""
import argparse, hashlib, os, re, subprocess, sys
from pathlib import Path
sys.dont_write_bytecode=True
from checks.extract import PINS
TARGET='b3b03c69d0a05d0f6420157130990c8281b42e54'

def check(repo,ref=TARGET):
    if not re.fullmatch('[0-9a-f]{40}',ref):
        raise ValueError('full Git commit required')
    env=dict(os.environ,GIT_NO_LAZY_FETCH='1',GIT_OPTIONAL_LOCKS='0',GIT_TERMINAL_PROMPT='0',
             GIT_NO_REPLACE_OBJECTS='1',GIT_ALLOW_PROTOCOL='')
    def git(*args):
        return subprocess.run(['git','-C',str(repo),*args],check=True,
                              stdout=subprocess.PIPE,stderr=subprocess.PIPE,env=env,timeout=60).stdout
    if git('cat-file','-t',ref).strip()!=b'commit':
        raise ValueError('not a commit')
    groups={k:[] for k in PINS}
    for line in git('ls-tree','-rz','--full-tree',ref).split(b'\0'):
        if not line: continue
        meta,path=line.split(b'\t',1)
        mode,kind,oid=meta.split()
        name=os.fsdecode(path.split(b'/')[-1])
        if mode not in (b'100644',b'100755') or kind!=b'blob' or name not in groups:
            continue
        groups[name].append((path.rpartition(b'/')[0],hashlib.sha256(git('cat-file','blob',oid.decode())).hexdigest()))
    print('Commit',ref)
    for name,rows in groups.items():
        print(name,'candidates',len(rows),'exact matches',sum(h==PINS[name] for _,h in rows))
    if any(len(rows)!=1 for rows in groups.values()):
        print('UNKNOWN: missing or ambiguous files; inspect the original source inventory.')
        return 2
    if any(rows[0][1]!=PINS[name] for name,rows in groups.items()):
        print('DIFFERENT: recheck the relevant bodies and assumptions before any reuse.')
        return 1
    if len({rows[0][0] for rows in groups.values()})!=1:
        print('UNKNOWN: matching files in distinct source directories.')
        return 2
    print('IDENTICAL FILES ONLY. Compilation, linkage, reachable use and the final firmware remain unverified.')
    return 0

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('repository',type=Path)
    p.add_argument('--commit',default=TARGET,help='full commit SHA, default is the standalone release')
    a=p.parse_args()
    try:
        sys.exit(check(a.repository,a.commit))
    except (ValueError,OSError,subprocess.SubprocessError) as exc:
        print('UNKNOWN: could not read local reference ('+type(exc).__name__+').',file=sys.stderr)
        sys.exit(2)
