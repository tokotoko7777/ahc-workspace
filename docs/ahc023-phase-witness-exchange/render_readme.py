
from pathlib import Path
import json,sys
p=Path(sys.argv[1])
load=lambda name:json.loads((p/(name+'.json')).read_text())
num=lambda x:f'{x:,}'
g=load('GATE_RESULT')
print('# AHC023: 日別の通行木と閉塞作物の組み替え')
print()
print('[公式問題](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a)・[公式本番の根拠](OFFICIAL_EVIDENCE.md)・[採否ゲート](PROTOCOL.md)・[理屈と検証](PROOF.md)・[汎用化提案](LIBRARY_FEEDBACK.md)。他参加者の解法は使っていない。')
formal=p/'authentic'/'summary.json'
if formal.exists():
 f=json.loads(formal.read_text())
 a=f['prior']; b=f['candidate']; winner,name=f['official_top3'][0]
 win=b['total']>a['total']; strict=b['total']>winner
 print(f'\n**本番と同じ2,000件**：旧{num(a["total"])} → 候補 **{num(b["total"])}点**（{b["equiv_place"]}位相当）。')
 print(f'首位{name} {num(winner)}点。'+('首位を同じ条件で超えた。' if strict else f'首位との差は{num(winner-b["total"])}点。')+('同条件の旧最良を更新。' if win else '旧の正式最良を維持。'))
 print(f'候補の最長{f["candidate_max_wall_s"]:.6f}秒。勝/同/負（旧版比）'+'/'.join(map(str,f['candidate_wtl_vs_prior']))+'。')
else:
 print('\n**正式最良1,590,450,800点（73位相当）を維持。** 本番首位sugim48は1,782,120,500点、差191,669,700点。新候補の本番順位は未判定。')
 print('保留の事前ゲート'+('は通ったが公開入力の全件採点を完了できなかった。' if g['passed'] else '未通過のため、候補で元の本番2,000件は未測定。'))
print('\n凍結候補は、収穫日と翌日の植付で通行の状態を共有し、日ごとに経路を取り直す。等点・小幅減点の別配置を一時的に試して最良合法解に戻す。木で通れないときに限って本来のグラフで代替経路を調べる。閉塞した広さだけを評価する案や、日別通路木にしただけの案は、通常時間では採用に至らなかった。候補ソースは [candidate.cpp](candidate.cpp)、固定記録は [CANDIDATE_FREEZE.txt](CANDIDATE_FREEZE.txt)。')
print('\n## 同じ1.700秒での最終未使用評価\n|群・対照|対照→候補|点差|最大改善を除外|勝/同/負|候補最大|\n|---|---:|---:|---:|---:|---:|')
for k,title in [('holdout','未使用64'),('stress','供給極端32')]:
 for arm,label in [('old','凍結旧版'),('speed','厳密高速対照'),('hot','以前の外周縮約・高速対照'),('extra','旧高速に追加時間')]:
  s=g['groups'][k][arm];w,d,l=s['wtl']
  print(f'|{title}・{label}|{num(s["old"])}→{num(s["candidate"])}|{s["delta"]:+,}|{s["without_largest"]:+,}|{w}/{d}/{l}|{s["max_wall"]:.6f}s|')
print('\n点は公式の整数絶対点。旧の追加時間腕は感度比較で、採用ゲートの同時間条件とは別。難度d別と最大悪化率は GATE_RESULT.json。公式Rustと独立の作業順再生で各合法解の点が一致。')
print('\n## 独立して試した構造')
print('- 長期閉塞作物を取り除く。解放面積を高く評価した初回は乱択より受理が少なく、単に空き地が増えることは収穫に結び付かない。正確な共通IDと区間の重なりを検査してから入れ直す案は改善した。')
print('- 固定の入口木を全日で使わず、収穫d／植付d+1を共有する日別の空き盤面から合法経路を取り直す。窓の途中で別の入口を使い、2レーンをまとめて変更できる。別開発32の620msでは高速対照24,296,850→24,654,800点。通常時間への移行では既存の初回実グラフ処理を十分に終える条件と、候補ごとの機会損失も比較した。')
print('- 同一出力の高速化は固定12件で全件一致。全盤面の時相共有と隣接の固定配列化・更新日の併合でCPU3.289→2.518秒。固定仕事の速度と、実時間で選べた手の質は区別する。')
print('- 全葉を同時に詰めるフロー、祖先作業日の暦合わせ、既存仕事の根経路の重なりを増やす木、熱で一時後退する探索、複数レーンの破壊再構築を差分評価。採用版以外もソースと開発CSVに残す。')
print('\n## 再現')
print("""```bash
g++ -std=gnu++23 candidate.cpp -o solver
./solver < input.txt > output.txt
bash reproduce.sh /path/to/official/tools-binaries /path/to/official/system-seeds.txt ./work held 2
```
CPU番号は taskset -pc $$ の範囲に変更する。未使用とストレスは別々の公式gen seedセット。固定仕事はバイト一致を確認できるが、実時間停止は多少揺れる。単一GNU C++23・ファイル冒頭のGCC最適化、追加オプション不要。実験用の同時間/増量対照のビルド条件は CONTROL_BUILDS.txt。Git書き込みと外部提出はしていない。""")
