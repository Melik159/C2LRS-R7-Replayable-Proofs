#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Replay on pinned Linux x86_64 tools, offline. Only the temporary directory is built."""
import argparse, hashlib, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.dont_write_bytecode = True
from checks.extract import render
ROOT = Path(__file__).resolve().parent
PINS = {
    "lean": "92c3d35b5bfaa5e0fea413a775d504cf46cd95e1345df61c2274f76779e7e023",
    "esbmc": "4f9e846eaa56be8ba0f6b50c5c2772b1e488e82ab35e4e71e79627b6eed2ce2b",
}

def require(condition, msg):
    if not condition:
        raise RuntimeError(msg)

def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024*1024),b''):
            h.update(chunk)
    return h.hexdigest()

def pinned(name,path):
    exe=shutil.which(path)
    require(exe is not None, f"{name} missing; specify --{name}")
    exe=Path(exe).resolve()
    require(digest(exe)==PINS[name],f"{name} binary SHA-256 mismatch; provide the pinned binary directly")
    return str(exe)

def replay(opt,tmp):
    # All generated files, including the .olean files, live here.
    logdir = Path(opt.logs).resolve() if opt.logs else None
    if logdir:
        require(not logdir.is_relative_to(ROOT),'choose a log directory outside the package')
        logdir.mkdir(parents=True,exist_ok=False)
    env = dict(os.environ,LEAN_PATH=str(tmp),LC_ALL="C",LANG="C")
    def run(name,cmd,rc=0):
        proc=subprocess.run(cmd,cwd=tmp,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                            timeout=210,encoding="utf-8",errors="replace")
        output=proc.stdout
        if logdir:
            (logdir/(name+".txt")).write_text(output)
        require(proc.returncode==rc,f'{name}: exit {proc.returncode}\n'+output[-1500:])
        return output

    lean=pinned('lean',opt.lean)
    print(run('lean-version',[lean,'--version']).strip(),flush=True)
    for part in ('AuthReplay','Examples'):
        shutil.copyfile(ROOT/'proofs'/(part+'.lean'),tmp/(part+'.lean'))
        run(part,[lean,'-DwarningAsError=true','-o',part+'.olean',part+'.lean'])
    source=(tmp/'AuthReplay.lean').read_text()
    names=re.findall(r'^theorem (\w+)',source,re.M)
    require(len(names)==len(set(names))==21,'theorem inventory changed')
    audit='import AuthReplay\n'+''.join('#print axioms C2Proof.'+i+'\n' for i in names)
    (tmp/'Audit.lean').write_text(audit)
    checked=run('axioms',[lean,'-DwarningAsError=true','Audit.lean'])
    axset=set()
    lines=checked.strip().splitlines()
    require(len(lines)==len(names),'incomplete axiom report')
    for line,th in zip(lines,names):
        result=re.fullmatch(r"'C2Proof\."+re.escape(th)+r"' depends on axioms: \[(.*)\]",line)
        require(result,'unexpected axiom report: '+line)
        axset.update(result[1].split(', '))
    require(axset<={'propext','Quot.sound'},'unexpected axioms '+str(axset))
    print('LEAN proofs:',len(names),'PASS. Axioms:',sorted(axset),flush=True)
    ex=len(re.findall(r'^example :',(tmp/'Examples.lean').read_text(),re.M))
    require(ex==12,'example inventory')
    shutil.copyfile(ROOT/'checks/negative.lean.txt',tmp/'Negative.lean')
    neg=run('lean-negative',[lean,'Negative.lean'],rc=1)
    require(neg.count("tactic 'decide' proved that the proposition")==5 and
            neg.count('is false')==5 and neg.count('error:')==5, 'negative Lean controls')
    print(f'LEAN examples: {ex} PASS. False statements rejected: 5/5',flush=True)
    if not opt.public_include:
        print('C++: NOT_RUN (supply --public-include and ESBMC)')
        return
    esb=pinned('esbmc',opt.esbmc)
    print(run('esbmc-version',[esb,'--version']).strip(),flush=True)
    for kind,binding,count in [('C',False,8),('B',True,10)]:
        src=render(opt.public_include,binding=binding)
        filename=kind+'.cpp'
        (tmp/filename).write_text(src)
        print(filename,'SHA-256',digest(tmp/filename),flush=True)
        for bits in ('32','64'):
            cmd=[esb,filename,'--'+bits,'-DCHECK_WORD='+bits,'--unwind','34','--quiet','--timeout','150s']
            body=run(kind+bits,cmd)
            require('VERIFICATION SUCCESSFUL' in body and ('Target: '+bits+'-bit') in body,
                    f'{kind}{bits} missing PASS or wrong word model')
            for i in range(1,count+1):
                code=f'{kind}{i:02}'
                require(re.search(r'^\s*PASSED\s+.*\b'+code+r'\b',body,re.M),'missing proof '+code)
            print(f'ESBMC {kind} {bits} bits: {count}/{count} PASS',flush=True)
        # Disprove an intentionally false *claim*, keep reference methods unchanged.
        # For C, acceptance must be reachable. For B, a failed call must be reachable.
        expr='ok' if binding else '!ok'
        label='NEG-'+kind
        control='__ESBMC_assert('+expr+', "'+label+'");'
        (tmp/filename).write_text(render(opt.public_include,control,binding=binding))
        body=run(kind+'-negative',cmd,rc=1)
        require('VERIFICATION FAILED' in body and
                re.search(r'^\s*FAILED\s+.*'+label+r'\b',body,re.M),f'{label} failure missing')
        print(f'{label} 64 bits: expected counterexample confirmed',flush=True)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lean',default='lean')
    parser.add_argument('--esbmc',default='esbmc')
    parser.add_argument('--public-include',type=Path,help='pinned public cpp/include directory')
    parser.add_argument('--logs',help='optional NEW directory outside this folder')
    opt=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='C2LRS-proof-') as td:
        replay(opt,Path(td))
    print('PASS for the executed checks only. Standalone firmware: NOT_ESTABLISHED.')
if __name__=='__main__':
    try:
        main()
    except Exception as exc:
        sys.exit("STOP: "+str(exc))
