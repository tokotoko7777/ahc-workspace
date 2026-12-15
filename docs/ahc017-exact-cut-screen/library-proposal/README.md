# 未確定項の下界を残して部分採点する

項目が独立に厳密評価でき、総和を最小にしたいときの小部品。確定していない項に負の値があり得るなら、見た項目だけの合計で悪化を判断できない。全ての下界を入れ、評価した項だけ差し替える。

```cpp
ahc::PartialLowerBound bound;
for (auto x : parts) bound.add(cheap_lower(x));
for (auto x : parts) {
    bound.resolve(cheap_lower(x), exact_delta(x));
    if (bound.above(0)) return Reject; // == 0なら同点扱いを変えない
}
```

AHC017では工事影響の両日と全代表始点。切断面まで調べる下界は正しいが、全体としては高コストだった。実際の改良は、開放だけの下界を日単位でキャッシュすること。部品の使い道は、節約した厳密評価よりも見積りの計算が安い場面。
