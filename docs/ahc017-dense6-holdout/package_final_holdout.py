#!/usr/bin/env python3
from pathlib import Path
import hashlib,json,shutil,subprocess,sys
r=Path(__file__).resolve().parent
p=r/'checkpoints'/'ahc017-dense6-holdout'
q=r/'checkpoints'/'ahc017-dense6-holdout-raw'
def cp(x):
    dest=p/x.relative_to(r);dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(x,dest)
for n in ('GATE.md','run_holdout.sh','build.sh','evaluate_gate.py','pack_holdout_checkpoint.py','package_final_holdout.py',
          'FROZEN_SOURCES.sha256','HOLDOUT_IDENTITY.sha256','HOLDOUT_BINARIES.sha256'):
    cp(r/n)
for x in sorted((r/'src').glob('*')):
    if x.is_file():cp(x)
for c in ('frozenholdout','frozenstress'):
    cp(r/'run'/c/'manifest.json')
    cp(r/'run'/c/(c+'.shards')/'plan.json')
for x in sorted((r/'results').glob('*')):
    if x.is_file() and x.name!='holdout-execution.log':cp(x)
v=json.loads((r/'results/GATE_RESULT.json').read_text())
notes=['# AHC017 独立確認', '',
       '既存14位相当は保護。凍結版の genuine 2,000 の扱いは GATE_RESULT.json の全ゲートを確認するまで変更しない。',
       '',f"結果 {'通過' if v['pass'] else '不通過'}。72ケース／288出力、公式と独立の両採点一致、切断なし。最大壁時間{v['wall_max']:.6f}秒。",
       '', '不満度は小さいほうが良い。W/T/L は候補から見た勝ち・同点・負け。',
       '', '|対象|対照|旧|候補|W/T/L|最大改善を外す|最大%悪化|',
       '|---|---|---:|---:|---:|---:|---:|']
for setname in ('natural','tight'):
    for arm,s in v[setname].items():
        t=s['all']
        notes.append(f"|{setname}|{arm}|{t['old']:,}|{t['new']:,}|{'/'.join(map(str,t['wtl']))}|{t['without_max_gain']:+,}|{t['worst'][3]:+.4f}%|")
notes+=['','候補、seed、入出力再現と採否条件は GATE.md / HOLDOUT_IDENTITY.sha256。追加対照 hard は再始動2の同時間腕。',
    '公式の採点器は凍結済みの zips から用意し、定義した環境変数 AHC017_GEN / AHC017_VIS / AHC017_SEEDS を渡す。',
    'コマンドは bash build.sh → bash run_holdout.sh → python3 evaluate_gate.py。',
    '入力を含む採点前凍結と生出力は別アーカイブにある。','']
(p/'README.md').write_text('\n'.join(notes))
files=[x for x in sorted(p.rglob('*')) if x.is_file() and x.name!='FILES.sha256']
sha=lambda x:hashlib.sha256(x.read_bytes()).hexdigest()
(p/'FILES.sha256').write_text(''.join(f'{sha(x)}  {x.relative_to(p)}\n' for x in files))
print('compact entries',len(files)+1)
subprocess.run([sys.executable,str(r/'pack_holdout_checkpoint.py'),str(q)],check=True)
