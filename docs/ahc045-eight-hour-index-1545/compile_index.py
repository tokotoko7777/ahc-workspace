from pathlib import Path
from hashlib import sha256
import sys
D=Path(sys.argv[1]);P=Path(__file__).resolve().parent
h='''# AHC045 15:00–15:45 JST　研究索引（2026-12-18）

この時間帯に本番検証・未使用ケース・提出・保護版更新はない。保護3,000の2,390,046,175,386（62位相当）を維持。人工だけの成功、使用済み固定対話の不採用、ライブラリの独立速度を別扱いする。新しい1問を入れるなら、以前の問いが救う小群の証明枠を先に確保する。

| JST | 仮説 | 結果と範囲 | ステージ | SHA256SUMS |
|--|--|--|--|--|
'''
for line in P.joinpath('ITEMS.tsv').read_text().splitlines():
 t,f,n,r=line.split('\t')
 c=sha256(D.joinpath(f,'SHA256SUMS').read_bytes()).hexdigest()
 h+=f'| {t} | {n} | {r} | `{f}` | `{c}` |\n'
P.joinpath('README.md').write_text(h)
