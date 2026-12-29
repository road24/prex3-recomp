#!/usr/bin/env python3
"""tools/match/variants.py FILE 0xADDR MODULE FUNC VARIANT.c [VARIANT.c ...]

Try several candidate rewrites of ONE function at the same time. Each VARIANT.c holds the complete new text of the
function (as setfunc.py takes it). Every variant is built in its own scratch copy of src/ and its own work directory
($MATCH_WORK-N), so they run in parallel and the repository is not touched. Prints one status line per variant
(IDENT / DIFF n / LEN ours/orig). Apply the winner with setfunc.py."""
import os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
file_, addr, module, func = sys.argv[1:5]; variants = sys.argv[5:]
base = os.environ.get('MATCH_WORK', ROOT + '/build/match')

def run(k):
    d = tempfile.mkdtemp(prefix='variant%d_' % k, dir=os.environ.get('TMPDIR', '/tmp'))
    try:
        shutil.copytree(ROOT + '/src', d + '/src')
        os.symlink(ROOT + '/third_party', d + '/third_party')
        subprocess.run([sys.executable, '-I', HERE + '/setfunc.py', d + '/' + file_, addr],
                       stdin=open(variants[k]), check=True, capture_output=True)
        env = dict(os.environ, MATCH_ROOT=d, MATCH_WORK='%s-%d' % (base, k), MATCH_JOBS='1')
        subprocess.run([HERE + '/build.sh', module], env=env, capture_output=True)
        for l in open('%s-%d/out/cur/result.txt' % (base, k)):
            p = l.split()
            if len(p) > 3 and p[1] == func: return ' '.join(p[3:])
        return 'FAILED TO COMPILE'
    finally:
        shutil.rmtree(d, ignore_errors=True)

with ThreadPoolExecutor(max_workers=min(len(variants), os.cpu_count())) as ex:
    for k, r in enumerate(ex.map(run, range(len(variants)))): print('%-30s %s' % (variants[k], r))
