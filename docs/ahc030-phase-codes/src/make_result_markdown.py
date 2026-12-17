import json,sys
from pathlib import Path
s=json.loads(Path(sys.argv[1]).read_bytes())
g=json.loads(Path(sys.argv[2]).read_bytes())
print('# 固定診断の結果')
print()
print('## 新規公式生成：通常12、ストレス6')
print()
print('NLL/Brierは油田の真の平行移動に対するケース平均。各ケース内で公式の実応答1 + 共通標準正規23の平均。低い方がよい。情報は油量三つ組への事前期待、bit/費用は合計費用に対して。無質問/1掘削を混ぜた対照は期待値で実測1掘削と異なる。絶対費用は共通スキャン監査用のみ。')
print()
print('| 層 | 腕 | 前半費用合計 | 合計情報 bit | bit/費用 | 個別位置I下界 bit | NLL | Brier | 公式スキャン点合計 |')
print('|---|---|---:|---:|---:|---:|---:|---:|---:|')
names={'off':'OFF','dig':'1掘削・実測','matched_dig':'掘削・同費用期待','other':'同k・既存方向','periodic':'周期3問'}
for strata in ('natural','stress'):
    for a,n in names.items():
        x=s[strata]['arms'][a];w=strata
        print(f"| {w} | {n} | {x['c']:.6f} | {x['joint']:.6f} | {x['joint_per_cost']:.6f} | {x['marg']:.6f} | {x['loss'][0]:.8f} | {x['loss'][1]:.8f} | {x['absolute_sum']:,.3f} |")
print()
print('## 対照から周期へのNLL改善')
print()
print('正値が改善。最悪は敗北の大きさ、最大1例除外はケース平均ではなく残りの合計。Brier悪化側も全ケースを表に含めた。')
print()
print('| 層 | 対照 | NLL平均改善 | Brier平均改善 | NLL勝/同/敗 | 最大改善1件除外 | NLL最悪 | 実応答のみNLL平均改善 |')
print('|---|---|---:|---:|---:|---:|---:|---:|')
for strata in ('natural','stress'):
    for a in ('off','dig','matched_dig','other'):
        x=s[strata]['periodic_gain'][a];name=names[a]
        w='/'.join(map(str,x['wins_ties_losses']))
        print(f"| {strata} | {name} | {x['gains'][0]:+.8f} | {x['gains'][1]:+.8f} | {w} | {x['nll_excluding_max']:+.8f} | {x['nll_worst']:+.8f} ({x['worst_case']}) | {x['actual_only_gains'][0]:+.8f} |")
print()
print('## 事前のゲート')
print()
jp={'joint_mi':'通常の合計bit/費用','nll':'通常のNLL平均','nll_outlier':'通常・最大改善1件除外','brier':'通常のBrier平均','count':'通常7件以上に勝つ','stress_brier':'ストレスBrier平均悪化上限','stress_nll_max':'ストレス最悪NLL上限'}
print('| 対照 | 条件 | 判定 |')
print('|---|---|---|')
for a,d in s['gate'].items():
    for k,name in jp.items():print(f"| {names[a]} | {name} | {'通過' if d[k] else '不通過'} |")
print()
print('ゲート全体:', '通過（次の開発を検討、未採用）' if s['pass'] else '不通過。元の成績を保持。')
print()
print('## 事後の機構内訳')
print()
print('distinctは公開位置の数に対する「異なる3問寄与三つ組の数」の比。同じ署名は応答列で区別できない。多重度・ノイズ・油田間和により、違う署名でも推定できるとは限らない。')
print()
for st,d in g.items():
    a=d['fraction_distinct_position_signatures']
    print(f"- {st}: 周期 {d['periods']}、既存方向内訳 {d['other_kind']}、distinct比 周期={a['periodic']:.4f} / 既存方向={a['other']:.4f}。")
