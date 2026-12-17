# later既出6の原本用生成器：ソースは照合、同一実行体を確認できず

**復元未実施／NO-GO。** 今回の目的は既出6の同じ原本の回収可否だけ。推定生成、公式本番、別版での再生成、新しいseed、clang/rustupのインストール、採点・時計は行っていない。

## 実際に追跡できたこと

- 元の [TOOLCHAIN](../ahc017-two-closure-envelope/TOOLCHAIN.txt)（Git blob e9d6297332a96753c736d713bf024407c62881ec）は、検証済み公式Gen/Visのlocked releaseを再利用し、 **rustc 1.85.1 (4eb161250 2025-03-15)**、Python 3.12.16 と記録。 [reproduce.sh](../ahc017-two-closure-envelope/reproduce.sh)（Git blob 5da76b76d61cb9d8632e14f7fac434ab7099790e）では公式ソースのCargo.lockを使ったrelease、[cases.py](../ahc017-two-closure-envelope/cases.py)（3201ad65b0710ff0b3d817e2b9c6d1795d524a38）はGenへ既出順のseedファイルと -d で空の出力先を渡し、6出力の各SHAを記録する。元のlater manifestで順序を固定でき、新たにseedを発行して置換する理由はない。
- [公式ツール](https://img.atcoder.jp/ahc017/a7a9e57e.zip)の既知SHA **a143383aef48481af19fe83d8bb2397feb641ca17bc6d5cb685ce085938c8ab7**。Library **ahc017-official-numeric-evidence-20261216.zip** 版0（9,406,929 B、圧縮SHA 29d252a9e99e88f38a3a394bb1240d0df2e935001c3dd503a0ce8f07c4b22fbf）の**tools.zipだけ**を開き、そのSHAとルート内ソースハッシュを確認した。正式seedやケース別採点、入力・stdout等の他メンバーは開いていない。

| ソース契約 | SHA-256 |
|---|---|
| tools/Cargo.lock | daa5a5d334c2f5a46c28b8210c9db9c012992af6f99600360d8cec4f651fb8e9 |
| tools/Cargo.toml | 314ee61ba6ba3b844dd409aa1f05ce12e04e0f768c51208b92bb35ec0b8b94da |
| tools/src/bin/gen.rs | 5e5bfda54eabc672dbbf1854c68cf6dec340fe918d7b299df7ab57f0c1a58c3d |
| tools/src/lib.rs | 37160e6d5cbc95b00be0f134462667f3baaf993592afa7fcf8acc903d4d6afbd |

## 実行体を同一と呼べない理由

- 元のlater run planは **Visの実行体SHA 4887ac7647a8806bc4b8b5350ec127e9855604e12a0fe149dd03697d4136ae87** を固定する一方、**その6入力を生成したGen実行体SHAを記録していない**。同じVis SHAの別開発があってもGen SHAは証明されない。以前のthree-day控えにあるGen 8b2569a4…はVis a9d43edd…と組で、今回のVisとは別。別の関節分解テープのGen 718221e3…もlaterを束ねないので代用しない。
- 二つの保存tarの目次にlaterの元入力なし。公式数値証拠ZIPの外側、内側の工具ZIPに公式Gen/Visの**実行体メンバーはなし**。現ホストx86_64で **cargo・rustc・rustupのPATH提供なし**、既知のRustインストール先と作業領域にAHC017公式Gen/Visを確認できず。別の以前の作業ホストは環境一覧の候補に出ていない。
- したがって、ソースの同一性と元の操作は追えるが、**当時のGen二値・そのハッシュ・対応ツール実行環境の組は未確認**。次にできることは元6入力を取得して既知SHAに照らすか、当時のGen（その6件に結び付く保存SHA付き）と実行環境を回収した上で、別許可後に元の6ID・順・SHAだけで原本を復元照合すること。別環境のRustからの推定ビルド、SHA1件不一致での続行、新しいseedによる補填は行わない。
