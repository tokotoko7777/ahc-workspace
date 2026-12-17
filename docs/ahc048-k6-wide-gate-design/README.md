# AHC048 K6/q30：幅広い独立ゲートの条件案（未実行）

[初見小段](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc048-k6-same-time-pilot)に続く案。今回のフォルダに新規入力、seed生成、ビルド、実時間、正式採点、採用変更はない。大きいKのq19検討とは混ぜず、親が排他の順番と実行を別に確認するまで起動しない。

- [幅・事前条件・停止](PROTOCOL_DRAFT.md)
- [層・予定件数](spec/cohorts.csv)
- [腕と固定資産](spec/arms.json)

候補の全1,000条件、K6/T16,006境界、160ms、元の2.4秒、同点/途中で旧を出す条件は小段から不変。広ゲート通過でも本番・既定変更は別判断。
