"""Read only the finished, independently checked 5,000-row ledgers. No solver inputs."""
import csv,hashlib,json,statistics
from pathlib import Path
root=Path('formal')
def read(path):return json.loads((root/path).read_bytes())
def sha(f):return hashlib.sha256(Path(f).read_bytes()).hexdigest()
rank=read('independent.json');primary=read('ranked/summary.json');audit=read('retest.json')
assert len(audit['records'])==audit['n']==100
assert [x['file']for x in audit['records']]==[f'{i:04}'for i in range(0,5000,50)]
assert len(audit['changed'])==sum(not(x['score_equal'] and x['dialogue_equal']) for x in audit['records'])
files=sorted((root/'ranked').glob('cases-*.csv'))
assert len(files)==20
rows=[x for f in files for x in csv.DictReader(f.open())]
assert len(rows)==len({z['seed']for z in rows})==len({z['input_sha256']for z in rows})==5000
assert [z['file']for z in rows]==[f'{i:04}'for i in range(5000)]
def active(z):return int(z['D'])>=3 and int(z['Q'])>=10*int(z['N'])
def low(z):return int(z['Q'])<18*int(z['N'])
def stats(rows):
 assert len(rows)
 n=len(rows);z={'n':n}
 for measure in ('score','added'):
  a=[int(x['incumbent_'+measure]) for x in rows];b=[int(x['candidate_'+measure])for x in rows]
  diffs=[y-x for x,y in zip(a,b,strict=True)]
  better=[(-1 if measure=='score' else 1)*x for x in diffs]
  def example(index):return {'file':rows[index]['file'],'old':a[index],'new':b[index],'delta':diffs[index]}
  best=max(range(n),key=better.__getitem__);worst=min(range(n),key=better.__getitem__)
  z[measure]=dict(old=sum(a),new=sum(b),delta=sum(diffs),trim=sum(diffs)-(diffs[best]if better[best]>0 else 0),
                  win=sum(x>0 for x in better),tie=sum(x==0 for x in better),loss=sum(x<0 for x in better),
                  best=example(best),worst=example(worst))
 z['same_dialogue']=sum(x['incumbent_output_sha256']==x['candidate_output_sha256']for x in rows)
 z['old_winner']=sum(int(x['incumbent_winner_added'])for x in rows)
 z['new_winner']=sum(int(x['candidate_winner_added'])for x in rows)
 z['gap_before']=z['old_winner']-z['added']['old'];z['gap_after']=z['new_winner']-z['added']['new']
 z['gap_closed']=z['gap_before']-z['gap_after']
 return z
pairs=dict(all=stats(rows),active=stats([z for z in rows if active(z)]),
           early_high=stats([z for z in rows if active(z)and low(z)]),
           large_high=stats([z for z in rows if active(z)and not low(z)]),
           outside=stats([z for z in rows if not active(z)]))
for stem in ('n','same_dialogue','old_winner','new_winner','gap_before','gap_after','gap_closed'):
 assert pairs['all'][stem]==pairs['active'][stem]+pairs['outside'][stem]
 assert pairs['active'][stem]==pairs['early_high'][stem]+pairs['large_high'][stem]
for name,k in [('incumbent','old'),('candidate','new')]:
 bound=rank[name];m=primary['arms'][name]
 assert pairs['all']['score'][k]==m['absolute']
 assert pairs['all']['added'][k]==m['own_added']==bound['own']
 assert pairs['all'][k+'_winner']==m['winner_added']==bound['winner']
 assert m['added_rank']==bound['rank']
assert primary['protected_ok']==(pairs['outside']['same_dialogue']==pairs['outside']['n'])
assert sum(int(x['archived_points'])for x in rows)==492832027444
assert tuple(pairs['all']['score'][key]for key in ['win','tie','loss'])==tuple(primary['arms']['candidate']['vs_incumbent'])
def elapsed(vals):return {'median':statistics.median(vals),'max':max(vals),'total':round(sum(vals),6)}
def wall(arm):return elapsed([float(r[arm+'_seconds'])for r in rows])
time=dict(candidate=wall('candidate'),incumbent=wall('incumbent'))
for name in ('prior','replay'):time['recheck_'+name]=elapsed([r['seconds_'+name]for r in audit['records']])
assert time['candidate']['max']<1.85
diag=dict(rank=rank,paired=pairs,timing=time,passed_protected=primary['protected_ok'],retest_changed=audit['changed'],
          source_sha256=sha('solver.cpp'),tables_sha256={str(f):sha(f)for f in files})
assert diag['source_sha256']==read('verified.json')['source']
(root/'paired.json').write_text(json.dumps(diag,indent=2)+'\n')
all0=pairs['all'];act=pairs['active'];ext=pairs['outside']
def wt(s):return '/'.join(f"{s[k]:,}" for k in ['win','tie','loss'])
def bad(z):
 a=z['worst']
 return f"{a['file']} : {a['old']:,}→{a['new']:,}（{a['delta']:+,}）"
tb=['# 5,000件の比較内訳','','[結果へ戻る](../README.md) / [全項目とCSVのSHA-256](../formal/paired.json) / [同一入力での比較台帳](../formal/ranked/)',
     '','絶対点は小さいほどよく、順位点は大きいほどよい。順位点は新旧の各ソルバを単独で加えた仮想1,086人の値。勝/同/敗は、旧版に対するケースごとの改善/同点/悪化で、どちらの列も候補側から見た件数。',
     '','|対象|件数|旧絶対点→新絶対点|勝/同/敗|順位点差|順位点の勝/同/敗|首位差の縮小|',
     '|---|---:|---:|---:|---:|---:|---:|']
for key,title in [('all','全体'),('active','変更対象'),('early_high','うち10N≤Q<18N'),('large_high','うち18N≤Q'),('outside','変更対象外')]:
 z=pairs[key];s=z['score'];p=z['added']
 tb.append(f"|{title}|{z['n']:,}|{s['old']:,}→{s['new']:,}|{wt(s)}|{p['delta']:+,}|{wt(p)}|{z['gap_closed']:+,}|")
a,b=all0['score'],all0['added'];h=time['recheck_prior'];j=time['recheck_replay'];v=time['candidate']
tb.extend(['',f"変更対象外で対話SHA-256が一致したのは{ext['same_dialogue']:,}/{ext['n']:,}。全体の首位差は{all0['gap_before']:,}→{all0['gap_after']:,}。自分の順位点差と首位差の縮小量は、同時に首位の点数も変わるため一致しない。",'',
           '## 悪化と時間','',f"- 絶対点の最大悪化（ケース番号）: {bad(a)}。改善が一番大きい1件を除いた合計差は{a['trim']:+,}。",
           f"- 順位点の最大悪化（ケース番号）: {bad(b)}。改善が一番大きい1件を除いた合計差は{b['trim']:+,}。",
           f"- 旧100件の壁時間は中央値{h['median']:.6f}→{j['median']:.6f}秒、最大{h['max']:.6f}→{j['max']:.6f}秒。前回と得点または対話が異なるのは{len(audit['changed'])}件。",
           f"- 候補の正式5,000件は中央値{v['median']:.6f}秒、最大{v['max']:.6f}秒。公式テスタの対話・プロセス起動を含む。ソルバ内の探索停止は1,320ms目安で、残った比較は必ず消化する。",
           '- 同一ソースでも時刻で探索を止める場合、機種・外部負荷で結果が変わり得る。保護領域の一致と代表再測定は今回の観測で、他機種での一致を保証しない。','',
           '## 順位点の丸め','','分母をn、絶対点が小さい相手をb人、同じ相手をt人（本人除外）とする。失敗者は比較には含めず分母にだけ残す。有効な1ケースの順位点は正値の四捨五入。次の整数式と、別実装による並べ替え・二分探索・DecimalのROUND_HALF_UPで照合した。','',
           '    (100000000 × (2n − 2b − t) + n) // (2n)','','ケース単位で丸め、最後に5,000個を加算する。旧と新を同時に入れて1,087人にはしない。元の1,085人の首位点は492,832,027,444。実際の提出・公式順位変更ではない。','',
           'この表は採否条件やソルバを変えるために使わず、検証後の内訳としてのみ保存。'])
Path('manual/EXTRA.md').write_text('\n'.join(tb)+'\n')
print('\n'.join(tb[:18]))
