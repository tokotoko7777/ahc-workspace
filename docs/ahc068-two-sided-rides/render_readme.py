
"""Summarize the retained AHC068 measurements without editing any solvers."""
import csv,json,sys
from pathlib import Path
base=Path(sys.argv[1])
load=lambda name:json.loads((base/(name+'.json')).read_text())
stat=lambda table,old=None:load(table if not old else table+'-vs-'+old)[table]
ft=lambda n:format(n,',')
def line(title,s):
 a,b=s['turns'];c,d=s['scores'];w,t,l=s['wtl']
 return (f'| {title} | {ft(a)} → **{ft(b)}** ({100*(a-b)/a:+.2f}%) | '
         f'{ft(c)} → **{ft(d)}** ({100*(d-c)/c:+.2f}%) | {w}/{t}/{l} | {s["max_s"]:.6f}s |')
print('# AHC068: 位置側と札側の両方から整列する\n')
gate=load('GATE_RESULT')
frozen=next(x.split('=',1)[1] for x in (base/'CANDIDATE_FREEZE.txt').read_text().splitlines() if x.startswith('source='))
selected=next(x.split('=',1)[1] for x in (base/'CANDIDATE_FREEZE.txt').read_text().splitlines() if x.startswith('arm='))
pub=stat('public100')['finalist']['overall']
if gate['passed']:
 print(f'**旧版を更新。** 公式配布100件、同じ1.680秒設定で **{ft(pub["scores"][0])} → {ft(pub["scores"][1])}点**。手数は {ft(pub["turns"][0])} → {ft(pub["turns"][1])}。別の未使用72件でも {gate["wins"]}/72 が速度改善だけの対照より良く、採用条件を満たした。')
else:
 print(f'**旧版を維持。** 公開100件の点は {ft(pub["scores"][0])} → {ft(pub["scores"][1])}。候補は未使用の採用条件を満たさず、研究版として保存。')
print('\n**本番1位は未判定。** 首位がPrussianBlueであること以外に、同じ150ケースと得点を検証できる資料が揃っていない。配布100の数値は本番総得点ではない。')
print('\n## 構造\n元盤面から続けるだけでなく、札の番号と置き場所を入れ替えた逆順列でも同じ合法操作ができる。1枚ごとに短い方を選び、最後に前半と、もう一方を逆順にした後半をつなぐ。等長の着地点は、他の札が2手続けて進む利点を実盤面で評価。順序を変更するときは、共通の前半を両側から復元する。詳しくは [方法と小例](METHOD.md)。')
print('\n## 通常1.680秒での比較\n「手数」は下がる方、「点」は上がる方が良い。勝/同/負は点数比較。速度のみは旧設計に厳密高速化を適用、追加対照はそれに1.810秒を付与。旧の260msでの635,532,772点とは比較条件が違う。')
print('\n| 群・対照 | 手数合計（削減率） | 公式点合計 | 勝/同/負 | 候補最大 |\n|---|---:|---:|---:|---:|')
for name,title in [('holdout','未使用48'),('stress','ストレス24'),('public100','公式配布100')]:
 print(line(title+'・旧版',stat(name)['finalist']['overall']))
 print(line(title+'・速度のみ',stat(name,'speed')['finalist']['overall']))
 if name!='public100':print(line(title+'・追加時間',stat(name,'extra')['finalist']['overall']))
print('\n通常解の最終3群で入力数172、全対照で計588出力を公式Rustと独立Pythonで照合し、全件が完全整列。加えて固定仕事の24件と開発を別途検証。出力は入力のseedやケース番号には依存しない（実時間停止によるゆらぎはある）。')
print('\n### 未使用の壁密度別・速度のみ対照\n| 群 | 壁辺数 | 件数 | 手数差（減少） | 得点差 | 勝/同/負 |\n|---|---|---:|---:|---:|---:|')
for name,title in [('holdout','未使用'),('stress','ストレス')]:
 for group,(lb,ub) in enumerate([(0,25),(26,65),(66,102),(103,380)]):
  r=stat(name,'speed')['finalist']['wall_density'][str(group)]
  w,t,l=r['wtl']
  print(f'| {title} | {f"{lb}以上" if group==3 else f"{lb}–{ub}"} | {r["n"]} | {ft(r["net_fewer"])} | {ft(r["gained"])} | {w}/{t}/{l} |')
print('\n## 開発時に見えた違い')
print('- 実盤面で第2手まで同じ札の移動を見た版は、別開発36件の同320msで46,123→44,967手、34勝2敗。')
print('- 逆順盤面を別個の再始動として加えるだけでは29,383手。途中で両方向を使うと26,355、共通前半再利用も行うと25,982。ともに同320ms・別開発24件、旧30,701手。')
print('- 目標1枚だけの最短を左右混合で厳密に計算する版は、直積BFSと959件で一致。局所では96件を短縮したのに、別開発36件では38,844→40,938手へ悪化。目標の1手を削ることと、盤面全体の長い交換を残すことは違う。')
print('- 厳密3→2は14,314人工窓で全列挙と一致。実ルート24件は6手しか減らず、全範囲索引も箱内より追加短縮ゼロ。既定外。')
df=stat('dev-final-long')[selected]['overall']
print(f'- 最終案は開発36件で {ft(df["scores"][1])}点だった **{frozen}**。選定後に凍結し、未使用を初めて採点。')
ff=stat('finalist-fixed')
x=ff['finalist']['overall']
print(f'- 最終候補の共通前半復元は全再構築と固定仕事24件で同一出力、CPU {x["cpu"][0]:.3f}→{x["cpu"][1]:.3f}秒。活性ビット集合の別試験も同一24件 CPU 4.595→2.348秒。一般部品は [ActiveStripIndex](library-proposal/README.md) として切り出した。')
print('\n[ケース別表の索引](EXPERIMENT_INDEX.md)・[基準](PROTOCOL.md)・[本番根拠](OFFICIAL_EVIDENCE.md)・[次の実験](NEXT_EXPERIMENT.md)。旧版は frozen.cpp、検証された最良研究版は candidate.cpp、派生ソースは実験の記録（すべてを採用したのではない）。')
print('\n## 再現')
print("""```bash
g++ -std=gnu++23 candidate.cpp -o solver
./solver < input.txt > output.txt

# 公式ツールのZIPを解凍した tools/ ディレクトリを指定
bash reproduce.sh /path/to/tools ~/ahc068-repro smoke 2
bash reproduce.sh /path/to/tools ~/ahc068-repro fixed 2
bash reproduce.sh /path/to/tools ~/ahc068-repro holdout 2
bash reproduce.sh /path/to/tools ~/ahc068-repro public100 2
```
CPU番号は taskset -pc $$ の範囲から指定。Python 3.10以上、Bash、GNU C++23、公式Rustのgen/vis。最適化はコード内のGCC pragma、追加コンパイルオプション不要。ケース番号は入出力されない。Gitや外部提出は行っていない。""")
