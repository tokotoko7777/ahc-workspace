"""Write the leading official-result block from already collected evidence."""
from pathlib import Path
import json,csv
root=Path.cwd();P=root/'authentic/audit'
z=json.loads((P/'summary.json').read_text());m=json.loads((P/'structural-summary.json').read_text())
g=json.loads((root/'results/gate-result.json').read_text());assert g['passed'] and z['n']==3000
n=z['candidate'];b=z['incumbent'];common=z['common_candidate'];previous=z['common_incumbent'];u=m['all'];d=u['sum']
won=common['score']>previous['score'];assert u['rank_delta']==common['score']-previous['score']
r=root/'README.md';old=r.read_text()
tag='## 一問でいくつ証明できるか'
assert tag in old
begin=old.splitlines()[0]
body=old[old.index(tag):]
head=[begin,'']
if won:
    head.append(f"**本番と同じ3,000件で{b['rank_eq']}位相当→{n['rank_eq']}位相当。** 共通基準で{previous['score']:,}→**{common['score']:,}点**（{u['rank_delta']:+,}、+{100*u['rank_delta']/previous['score']:.3f}%）。今回版を当時の参加者1,299人に加えての順位。首位nikajは同じ基準で{common['nikaj']:,}点、差は{u['rank_gap']:,}点。首位未達。")
else:
    head.append(f"**正式の最良版は64位相当を維持。** 今回は候補{n['score']:,}点（{n['rank_eq']}位相当）、旧{b['score']:,}点。共通基準での差は{u['rank_delta']:+,}点で、候補は正式な最良版を更新しなかった。")
head+=['',f"道路長は{z['raw_incumbent']:,}→{z['raw_candidate']:,}（{u['raw_pct']:+.3f}%、{u['w']:,}勝{u['t']}分{u['l']}敗）。全件合法・公式と独立採点一致、小群{z['eligible_small']:,}すべて正準MST。最大実時間{z['max_wall']:.6f}秒、最大ソルバCPU{u['max_cpu']:.6f}秒。新旧を同じ基準に置いた際の最小値更新は{common['minima_changed']}件。順位は公開数値の再現であり、外部への新規提出はしていない。",'']
a=g['packed']['all'];t=g['packed']['hold_natural'];v=g['packed']['stress']
head.append(f"[事前に凍結した未使用ゲート](GATE_RESULT.md)：122件×4腕で全条件通過。自然64件で旧比{t['vs']['base']['score']['p']:+.3f}%、遠方圧縮比{t['vs']['far']['score']['p']:+.3f}%、二群版比{t['vs']['recut']['score']['p']:+.3f}%。固定ストレス58件で旧比{v['vs']['base']['score']['p']:+.3f}%。")
head.extend(['',body.partition('## 保存したもの')[0],'## 本番で何が変わったか','',f"候補は総質問{d['queries']:,}（早期{d['early']:,}）。前段の応答を小群へ再利用できたのは延べ{d['passive']:,}群、新しい遠方一括照会で{d['far_solved']:,}群。終盤追加の{d['core_q']:,}問で、所属の変更を{d['core_changes']:,}件採った。三群による{d['three_gain']:,}と、二群による{d['repart_gain']:,}の確実な局所短縮を足して{d['core_gain']:,}。同じ全質問で終盤だけ戻したときの値との差で、前工程の効果は含まない。",''])
head.extend(['|区分|件数|道路長の変化|勝/分/敗|相対点差（共通基準）|','|---|---:|---:|---:|---:|'])
for k,v in m.items():
    if len(k)<9 and k.startswith(('m','l')) and v['n']:
        head.append(f"|{k}|{v['n']:,}|{v['raw_pct']:+.3f}%|{v['w']}/{v['t']}/{v['l']}|{v['rank_delta']:+,}|")
head+=['',f"最悪悪化は入力{u['worst_file']}の{u['worst_pct']:+.3f}%。最大改善一件を外しても道路長の合計差は{u['without_best']:+,}。3%超の悪化は入力番号順で連続最大{u['longest3']}件。本番の結果から係数・候補を選び直していない。",'',
       '- [3,000件集計](authentic/audit/summary.json)、[層別・質問数](authentic/audit/structural-summary.json)、[ケース別数値](authentic/audit/)。','']
if '## 保存したもの' in body:head.append('## 保存したもの'+body.split('## 保存したもの',1)[1])
r.write_text('\n'.join(head))
