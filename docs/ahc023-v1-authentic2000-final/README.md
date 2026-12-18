# AHC023 frozen V1: exact authentic local replay

**1,698,134,600** on all 2,000 original inputs. Same-input prior frozen reference
**1,614,347,600**, gain **+83,787,000**, 2000W/0T/0L.
Score-position equivalent against 909 published historical rows:
**14** (other tied rows 0).
Original winner **sugim48 1,782,120,500**.
Still 83,985,900 points below the original first.

The actual generated 2,000 inputs all matched the old immutable raw
file digest in official seed order and the published metadata. Full
native judge and independent Python work replay both authenticated
every candidate tape. Each score was an exact integer with no
rounding/division ambiguity for 100 months and 20×20 fields.
Historical benchmark times were on a separate machine and are not
claimed as speed changes. New maximum wall 1801.6873 ms,
median 1712.1892 ms, peak RSS 19,676 KiB.
No code was tuned on these inputs, and no official submission was made.
2 executor interruptions affected only unfinished attempts with no stdout/stderr or timing receipts. They were quarantined and restarted under separate approval; completed cases were not rerun.
The bounded copy only exits after a saved case and lock release at a predeclared 25-new-case maximum. See BATCH_EXIT.diff and BATCH_PROTOCOL.json. It does not change any timed solver calls.

[Official rules](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a),
[final rank metadata](https://atcoder.jp/contests/ahc023/results/json),
[official score table](https://img.atcoder.jp/ahc_standings/ahc023/result.csv).
The reproducible single-file source pins and score metadata archives
are in PLAN_PINS.json/PRIOR_GIT_BLOBS.json. Only score/timing/digest
rows and not raw genuine input bodies or output tapes are staged.
