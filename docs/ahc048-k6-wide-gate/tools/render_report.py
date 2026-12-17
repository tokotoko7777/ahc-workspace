from pathlib import Path
import json,sys,math
root=Path(sys.argv[1]);x=json.loads((root/'summary.json').read_bytes())
y=json.loads((root/'wide-metrics.json').read_bytes())
print('# 独立広ゲートの数値')
print()
print('事前ゲート:', '全条件通過' if x['passed'] else '不通過（判定条件は変更しない）')
print('正式未評価。金額は公式絶対費用、低い方が良い。')
print()
print('| 層 | 件数 | 同時間旧A | 同計算影B | K6候補D | vs A 低下 | vs B 低下 |')
print('|---|---:|---:|---:|---:|---:|---:|')
labels={'all':'全適用','natural':'自然','boundary':'T16,006','highD':'D10,000','highD-k6-boundary':'高D / T16,006','highD-k6-long':'高D / T64,000'}
for k in labels:
 a=y['abs'][k];d=a['summed']
 def diff(u):return f"{100*(u-d['D'])/u:.3f}%" if u else '未判定'
 print(f"| {labels[k]} | {a['n']} | {d['A']:,} | {d['B']:,} | {d['D']:,} | {diff(d['A'])} | {diff(d['B'])} |")
print()
for k,v in x['gates'].items():print('- '+k+': '+('通過' if v else '不通過'))
print()
g=x['off_guard'];m=g.get('mean',{}).get('upper95');w=g.get('width',{}).get('upper95');t=g.get('tail')
print(f"対象外の絶対費用logの事前ガード: 平均上限 {m}、幅上限 {w}、最大tail {t}。")
print(f"q30を完成: B {x['q30_completed_B']}、D {x['q30_completed_D']}。選択 {x['q30_choices']}。")
print(f"ライブ壁の範囲 {x['live_min']:.9f}〜{x['live_max']:.9f}秒。人工時計（壁）の値はここに含まない。")
