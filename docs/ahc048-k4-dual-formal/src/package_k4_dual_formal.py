#!/usr/bin/env python3
"""Package AHC048 K4 dual official-case replay, never execute a solver."""
from pathlib import Path
import csv,json,hashlib,sys,shutil,tarfile
base=Path('run/k4-dual-formal-2000');target=Path(sys.argv[1])
a=json.loads((base/'audit.json').read_text())
p=json.loads(Path('run/k4-dual-formal-solo9/solo.json').read_text())
z=json.loads((base/'readback.json').read_text())
assert z['raw_each_sha_and_judge_checked']==a['n']==a['valid']==2000
assert z['new_on_joint']==a['new_relative'] and z['old_on_joint']==a['old114_on_joint']
assert p['pass'] and a['valid']==z['valid']
assert not target.exists()
for f in ('results','src','protocol','prior','delivery'): (target/f).mkdir(parents=True)
for k in ('k4_dual.cpp',):shutil.copyfile(Path('run')/k,target/'src'/k)
for k in ('k4_dual_formal_run.py','k4_dual_formal_audit.py','k4_dual_formal_audit_recovery.py','k4_dual_formal_readback.py','run_k4_dual_formal.sh','k4_dual_formal_solo_plan.py','replay.py','replay_bits.py','cases.py','make_k4_dual_submission.py','smoke_k4_dual_submission.py','package_k4_dual_formal.py'):
    shutil.copyfile(Path('stage')/k,target/'src'/k)
for k in ('K4_DUAL_FORMAL_PROTOCOL.md','k4-dual-formal-frozen.sha256','k4-guard-v3-frozen.sha256'):
    shutil.copyfile(Path('stage')/k,target/'protocol'/k)
for k,q in [('run/k4-guard-v3/summary.json','negative-v3-pass.json'),
            ('run/k4-dual-v2-56/summary.json','v2-no-pass.json'),
            ('run/k4-dual-hold48/summary.json','v1-no-pass.json'),
            ('run/k4-dual-formal-preflight/preflight.json','baseline114-preflight.json')]:
    shutil.copyfile(k,target/'prior'/q)
for k in ('audit.json','readback.json','run.json','audit-initial-error.txt','audit-recovery.diff'):
    shutil.copyfile(base/k,target/'results'/k)
for k in ('run.log','lock-start.txt','lock-release-observed.txt','batch-start.txt','batch-end.txt','solo-start.txt','preflight-start.txt'):
    shutil.copyfile(Path('run')/('k4-dual-formal-'+k),target/'results'/k)
shutil.copyfile('run/k4-dual-formal-solo9/solo.json',target/'results'/'solo9.json')
shutil.copyfile('run/k4-dual-formal-solo9/run.json',target/'results'/'solo9-run.json')
shutil.copyfile('run/k4-dual-formal-solo9/worker-6/results.csv',target/'results'/'solo9.csv')
shutil.copyfile('stage/K4_DUAL_LANE_POOL_NEXT.md',target/'NEXT.md')
def sanitized(f,out):
    rows=list(csv.DictReader(Path(f).open()))
    for r in rows:r.pop('input_path',None)
    with Path(out).open('w') as w:
        t=csv.DictWriter(w,fieldnames=rows[0].keys());t.writeheader();t.writerows(rows)
    return rows
for k in ('audit-cases.csv','worst-relative.csv','worst-absolute.csv'):
    sanitized(base/k,target/'results'/k)
sanitized('run/k4-dual-formal-preflight/baseline114.csv',target/'results'/'baseline114.csv')
sanitized('run/k4-dual-formal-prereg/solo9.csv',target/'results'/'solo9-inputs.csv')
for k in ('submit.cpp','submit.diff','toolchain.txt','smoke.json'):
    shutil.copyfile(Path('artifacts/k4-dual-formal-delivery')/k,target/'delivery'/k)
shutil.copyfile(base/'history-recalc.csv',target/'results'/'history-recalc.csv')
cases=list(csv.DictReader((target/'results'/'audit-cases.csv').open()))
def emit(name,rows):
    with (target/'results'/name).open('w') as f:
        w=csv.DictWriter(f,rows[0].keys());w.writeheader();w.writerows(rows)
for r in cases:
    r['absolute_delta']=int(r['new_abs_valid'])-int(r['old114_abs'])
    r['relative_delta']=int(r['new_joint_relative'])-int(r['old114_joint_relative'])
emit('regressions.csv',sorted((r for r in cases if r['absolute_delta']>0 or r['relative_delta']<0),key=lambda r:r['relative_delta']))
emit('slowest.csv',sorted(cases,key=lambda r:float(r['wall']),reverse=True)[:25])
gz=target.parent/'ahc048-k4-dual-formal-raw.tar.gz'
assert not gz.exists()
# Keep all 6,000 outputs/logs, worker CSV, and probe outputs and tool gen inputs outside Git.
rawfiles=[]
for root in (Path('run/k4-dual-formal-solo9'),base):
    rawfiles.extend(sorted(f for f in root.glob('worker-*/*')
                           if f.suffix in ('.out','.err','.judge','.csv','.check-error','.judge-err')))
rawfiles.extend(sorted(Path('run').glob('k4-dual-formal-solo-*/in/*.txt')))
assert len(rawfiles)>=2000*3+7+9*4+1
rawfiles=sorted(rawfiles)
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
with (target/'results'/'raw-member-sha256.txt').open('w') as f:
    for path in rawfiles:f.write(f'{digest(path)}  {path}\n')
with tarfile.open(gz,'w:gz',compresslevel=1) as tar:
    for path in rawfiles:tar.add(path,arcname=str(path))
gz_sha=digest(gz)
(target/'RAW_ARCHIVE_SHA256.txt').write_text(f'{gz_sha}  {gz.name}\n')
t=a['slices'];sc=[]
for k in ('all','eligible','off','off_T_K4','off_K','short_T_6000','low_D','mid_D','high_D','eligible_low_D','eligible_mid_D','eligible_high_D'):
    x=t[k];w,eq,l=x['wtl_absolute']
    sc.append(f"|{k}|{x['cases']}|{x['valid']}|{x['old_abs_sum']:,}|{x['new_abs_valid_sum']:,}|{w}/{eq}/{l}|{x['relative_gain']:+,}|{x['q19']}/{x['q38']}|")
leader,top=a['top_joint_public'][0]
readme=f'''# AHC048 同一公式2,000：K4二レーンの真正結果
 
公開本番と同順の2,000（各入力SHA、全1,205歴史行、旧114台帳を先に照合）。新候補Dは ^k4_dual.cpp^ の **^dual-portfolio 0^モード**だけを1回ずつ実行し、AtCoderへの提出はしていない。旧114列は前回真正採点の ^new_abs_valid^。元の2つの保留不通過およびV3新規48通過は先行stageのまま。
 
- 新相対 **{a['new_relative']:,}**（**{a['rank_equivalent_new']}位相当**）、同じ新min基準の旧114は **{a['old114_on_joint']:,}**（{a['rank_equivalent_old_on_joint']}位相当）、差 **{a['delta_on_joint']:+,}**。元の公開min基準で復元した旧比較は{a['old114_relative']:,}、{a['old114_rank']}位相当。
- ケース最小の更新{a['minima_changed']}。共通基準の歴史先頭{leader} **{top:,}**、差 **{a['gap_to_joint_leader']:,}**。公開元の首位{a['public_original_winner'][0]} {a['public_original_winner'][1]:,} は同じ表から再現。0/無効は最小値から除きその行の点は0。正の整数点を整数half-up二式。公式[問題・式](https://atcoder.jp/contests/ahc048/tasks/ahc048_a)、[ケース番号](https://img.atcoder.jp/ahc_standings/ahc048/input.csv)、[各人の絶対点](https://img.atcoder.jp/ahc_standings/ahc048/result.csv)、[順位JSON](https://atcoder.jp/contests/ahc048/results/json)。
- 全{a['valid']:,}が公式Rust／独立のbitsetとBFSで合法・合致。最大単独壁 **{p['max_wall']:.9f}s**（新規9/9、CPU6のみ）。7worker並行の最大壁 **{t['all']['max_wall']:.9f}s**（別計測）。本番の制限3秒。AtCoder上の壁時計ではない。本番2,000の再計測やパラメータ変更、提出やmain更新なし。
 
|層|件数|有効|旧絶対費用|新有効費用|絶対勝/分/敗|新共通相対差|q19/q38採用|
|---|---:|---:|---:|---:|---:|---:|---:|
{chr(10).join(sc)}
 
適用{t['eligible']['cases']}は{t['eligible']['wtl_absolute'][0]}勝、絶対費用 **−{100*t['eligible']['abs_gain_valid_pairs']/t['eligible']['old_abs_sum']:.2f}%**。適用の75件はq38、残り1件は旧解。非対象1,924の構築時間はコードの記録上すべて0。個々のケースにlive実測差があり、この差を自動で0に置換しない。相対の最大悪化1985（K14、−12,359,725、費用39,587→186,641）、絶対の最大悪化1790（K14、44,277→221,305）とも新枝の適用外。live差の原因は各ケースで断定しない。短T≤6,000は候補構築0、9勝266同1敗、相対+38,098,554。差の追跡は[全悪化](results/regressions.csv)と[絶対悪化上位](results/worst-absolute.csv)。
 
本番は17:00:18 JSTロック→17:00:42–17:12:21 JSTの7 worker。後処理だけが引数名の衝突で止まり（[初回](results/audit-initial-error.txt)）、変数名変更の[差分](results/audit-recovery.diff)を別ファイルにして元の生ログから監査。実ロックの空きを17:12:54 JSTに再確認。凍結C++、収集済み生出力、採点をやり直していない。独立readbackで全公式stdout・全件SHA・歴史1205行を再照合。
 
[事前計画](protocol/K4_DUAL_FORMAL_PROTOCOL.md)、[集計](results/audit.json)、[個票](results/audit-cases.csv)、[歴史行再計算](results/history-recalc.csv)、[読戻し](results/readback.json)、[再現](REPRODUCE.md)、[ライブラリ候補の次仮説](NEXT.md)。全出力・stderr・採点生ログは分離tar、[メンバーSHA](results/raw-member-sha256.txt)で全件を再読出し可能。[114の旧成果](../ahc048-contiguous-dose-render-formal/)に入力・公開表の固定方法。
 
## 1ファイル化
 
凍結 ^src/k4_dual.cpp^ は明示モード、本当に引数なしで動かすなら既定の文字列だけを変更した ^delivery/submit.cpp^。独自ヘッダなし、ソース内のGCC O3。生成コマンドとローカルの公式/独立スモーク結果は[再現手順](REPRODUCE.md)と[smoke](delivery/smoke.json)。実提出はしていない。
'''
(target/'README.md').write_text(readme.replace('^',chr(96)))
print('RAW',len(rawfiles),gz_sha,gz)
print('STAGE',target)
