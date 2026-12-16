"""Build report appendix and final run summary from completed local CSVs."""
import csv,json,re,sys
from pathlib import Path
D=Path.cwd();desk=D/'publication';run=D/'results'
a=json.loads((desk/'layout.json').read_text())
corpus={}
for k,(cohort,n) in a.items():
 r=list(csv.DictReader((run/k/'scores.csv').open()))
 assert len(r)==n,(k,len(r),n)
 corpus[k]={}
 for x in r:corpus[k].setdefault(x['arm'],{})[x['file']]=x
def fn(x,arm,ref):
 v=x[arm];w=x[ref]
 assert set(v)==set(w)
 t=[int(v[k]['score'])-int(w[k]['score'])for k in v]
 return sum(t),sum(z<0 for z in t),sum(z==0 for z in t),sum(z>0 for z in t),max(t),sum(t)-min(0,min(t))
def fmt(q):
 return f"差{q[0]:+d}、{q[1]}勝{q[2]}分{q[3]}敗、最悪悪化{max(0,q[4])}、最大改善1件を除いた差{q[5]:+d}"
def vals(x,arm):
 v=x[arm].values()
 return *(sum(int(r[k])for r in v)for k in ('score','C','Q','M')),sum(float(r['cpu'])for r in v),max(float(r['seconds'])for r in v)
x,y=corpus['held-rep'],corpus['held-rep-stress'];groups=[(x,"自然52"),(y,"長経路24")]
chosen='chooseJoint';paired='chooseCap'
gate='first chooseJoint' in (run/'held-decision.txt').read_text().splitlines()
wmax=max((float(z['seconds']),k,z['arm'],z['file'])
  for k,c in corpus.items()if k not in ('fixed','afixed') for v in c.values()for z in v.values())
half=[z for k,c in corpus.items()for a0 in c.values()for z in a0.values()]
unique=len({z['seed']for z in half});assert unique==188 and len(half)==1712,(unique,len(half))
rss=max(int(re.search(r'MEM (\d+)',s)[1])for s in (run/'rss.txt').read_text().splitlines())
out=['\n## SHA固定後の完全に新しい保留76\n',
 '| 保留 | 47位相当原本 | 旧増量 | 旧枠延長 | 容量のみ | 容量＋共同（固定候補） |',
 '|---|---:|---:|---:|---:|---:|---:|']
for z,name in groups:
 out.append('| '+name+' | '+' | '.join(str(vals(z,k)[0])for k in ('base','more','more255',paired,chosen))+' |')
out.append('')
for z,name in groups:
 old=min(('more','more255'),key=lambda k:vals(z,k)[0])
 out.append('- '+name+'、固定候補対'+old+': '+fmt(fn(z,chosen,old))+'。同じ容量で共同なし対'+old+': '+fmt(fn(z,paired,old))+'。固定候補対共同なし: '+fmt(fn(z,chosen,paired))+'。')
 out.append('  固定候補のΣ(C,Q,M)='+str(vals(z,chosen)[1:4])+'、共同なし'+str(vals(z,paired)[1:4])+'。CPU合計 旧'+f"{vals(z,old)[4]:.3f}秒、共同なし{vals(z,paired)[4]:.3f}秒、固定候補{vals(z,chosen)[4]:.3f}秒。")
out.extend(['', '保留ゲートは'+('通過。候補は本番順位の再検証対象。' if gate else '未通過。旧増量に対する容量の改善と、共同変更を追加する根拠を区別する。共同なし対照は保留前に同時にSHAを固定してあるが、主候補との置き換えを保留後に行わない。後続に別の新規保留を用意するなら、そのまま無調整で検証する。'),
 '今回の正式最良は変更なし。本番と同じ2,000件を新たに開いていない。'])
out.append(f'\n全新規{unique}入力、{len(half)}出力が測定時の公式採点と独立採点で一致し、合法・全目標へ最短X。通常実行の最大壁時計{wmax[0]:.6f}秒（{wmax[1]}/{wmax[3]}、{wmax[2]}。計測専用モードを除く）。長経路開発の4大ケース・3版の最大RSS {rss:,} KiB（読み出した範囲のみ、全ケース最大との主張ではない）。再接続時の長経路開発は出力SHAと同じ順序を照合して残りのみ再開した。')
with (desk/'STUDY.md').open('a')as f:f.write('\n'.join(out)+'\n')
print('hold_gate',gate, 'output_count',len(half),'unique_input',unique,'maxwall',wmax,'mem',rss)
print('\n'.join(out))
