# SPDX-License-Identifier: GPL-3.0-only
"""The loop it comes with (app/first_loop.tadloop) is in slot 1, and nowhere else: a new FM-1 begins with empty loops of 16 steps and the MOTORIK beat, and so does one after RESET. LOAD brings it; something of
yours can be saved over it, and when that is deleted it is there again. After tools/build.sh --host: python3 tests/first_test.py"""
import os, subprocess
from concurrent.futures import ThreadPoolExecutor
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(R, 'build', 'sim', 'first')
os.makedirs(D, exist_ok=True)
ENV = {k: v for k, v in os.environ.items() if k != 'TADPOLE_EMPTY'}
def run(name, script, img=''):
    open(os.path.join(D, name + '.txt'), 'w').write('usb unplug\nmaster 4096\n' + script)
    p = subprocess.run([os.path.join(R, 'app/build/host/tadpole_host'), name + '.txt', '.'], cwd=D, env={**ENV, 'FM1B_FLASH': img}, capture_output=True, text=True)
    return [name + ': ' + l for l in (p.stdout + p.stderr).split('\n') if 'FAIL' in l] + ([name] if p.returncode else [])
NONE = 'wait 4000\nexpect td 1\nexpect bpm 120\ntap SEQ\nturn SELECT 1\nexpect ts -1\nexpect tn 16\nturn SELECT 1\nexpect ts -1\nexpect tn 16\nexpect Ln 0\nexpect Lu 0\n'
LOOPS = 'expect td 11\nexpect bpm 165\nturn SELECT 1\nexpect ts 9\nexpect tn 64\n'
CLEAR = 'press REC\nwait 400\nturn SELECT %d\ntap EDIT\nrelease REC\nwait 60\nexpect ts -1\nexpect tn 16\n'
RESET = 'tap HOME\ntap GLO\nturn SELECT 9 100\nturn K1 1\nwait 100\npress SAVE\nwait 2400\nrelease SAVE\nwait 1500\n'
# a new one: nothing in the loops, and REC takes the first, sixteen steps long
jobs = [('new', NONE + 'tap HOME\ntap REC\nwait 2100\nexpect te 1\nexpect tt 1\nkey 3 down\nwait 200\nkey 3 up\nwait 2000\nexpect te 0\ntap PLAY\n', ''),
# slot 1 has it: LOAD, it plays; emptied, the loops are sixteen steps again
        ('load', NONE + 'tap SAVE\nexpect Ju 1\nexpect Jd 1\nexpect Jt 1\nshot load.png\ntap SAVE\nwait 1500\nexpect Jf 1\nturn SELECT -2\n' + LOOPS + 'tap PLAY\nwait 2000\ntap PLAY\nwait 300\n' + CLEAR % -3 + CLEAR % 1, ''),
        ('reset', NONE + 'tap SAVE\ntap SAVE\nwait 1500\nexpect Jf 1\n' + RESET + NONE + 'tap SAVE\nexpect Ju 1\n', ''),
# over it, with something of yours
        ('over', NONE + 'turn SELECT -2\nturn K1 -1\nexpect td 0\nturn SELECT 1\ntap REC\nwait 2100\nkey 3 down\nwait 200\nkey 3 up\nwait 2200\nexpect te 0\ntap PLAY\nwait 300\ntap SAVE\nexpect Jd 0\nshot over.png\nexpect Jt 2\nturn K1 -1\nexpect Jt 1\ntap SAVE\nwait 3000\nexpect Lu 0\nflash_dump over.bin\n', '')]
with ThreadPoolExecutor(4) as ex: bad = sum(ex.map(lambda a: run(*a), jobs), [])
bad += run('back', NONE + 'tap SAVE\nexpect Ju 1\nexpect Jd 1\ntap SAVE\nwait 1500\nexpect td 0\nexpect Jf 1\ntap SAVE\nturn SELECT 2\nexpect Jd 2\nexpect Jt 1\ntap SAVE\nwait 1500\nexpect Jf 0\ntap SAVE\nexpect Ju 1\nturn SELECT 2\nexpect Jd 1\nexpect Jt 1\ntap SAVE\nwait 1500\nexpect td 11\n', 'over.bin')
for b in bad: print('FAIL', b)
if bad: raise SystemExit(1)
print('the loop it comes with: all passed')
