# AHC069 admissions: exact known leases vs empirical premium demand (fixed, not adopted)

Retain the [verified incumbent](../ahc069-departure-shapes/): 1,461,766,259,085 over the original 2,000 (520th equivalent, leader asi1024 1,981,252,894,878). Original cases never opened. Own incumbent source SHA256 e23f8e2d1f7300f7754b5462765974d4a818289f1385b6eeac06027108aecdc3 and [official problem/tools](https://atcoder.jp/contests/ahc069/tasks/ahc069_a). Keep this separate from the prior [relocation and exact coverage](../ahc069-deferred-batch-and-release/) experiments. The gate and pools were set before scoring; neither result supports an online timed trial.

## Which information changes

A current park snapshot includes currently known occupancy and the exact already accepted departure times, plus solely already observed past (arrival, departure, size, value). Choose a single actual current rectangle under the existing solver's rule; all accept arms share its exact legal footprint and integer receipt. No moves are introduced. The state process returns five yes/no decisions before the driver opens the separate real future file.

- **0 original**: existing six-time congestion curve, attendees assumed still present; original density threshold.
- **1 six release**: same curve and demand, already implemented six-point known-departure control. Not a new idea.
- **2 event release**: same functional form and current total cost, integrate at every known departure exactly. Within each intervening segment, congestion is a clamped shifted exponential; solve its two threshold times and use its closed-form primitive. Rental fee, geometry, applicant priority and old mean from observed history are unchanged; only release timing/economic integration differs.
- **3 total history**: actually occupied prior guests release on their known times. Future expected area under an empirical stationary history assumption is λ times the average of size × min(past duration, future time) across prior applicant types. At each release/type event, this profile is piecewise linear; integrate the marginal amount of capacity the current applicant would occupy over a soft capacity. The factor .86 for effective area repeats a previously documented shadow pricing slack, not a legal cap.
- **4 higher-density history**: identical to 3, but only past types with value per area-time at least the currently observed applicant's are considered in projected competition. The receipt computation and baseline scale remain the same.

750 integral instances independently validated with dense time quadrature. Candidate does not predict the contest RNG or read any future arrivals. Offline, every current decision is evaluated with the identical **old** no-relocation reserve and layout routine over the next 96 actual legal inputs (32 also recorded), including current fees. This small counterfactual probe is not a full game simulation/adoption test and successive windows can overlap. The major gain exclusion clusters every snapshot from one public-generator case.

## Outcome

Randomly sample within the near-cutoff band and old action strata, before any alternative is run. On 4 naturally generated and 4 low-capacity generated official inputs (all incumbent transcripts legal and matching both judge and replay), 144 sampled profiles. There is a valid common footprint for 52 natural and 57 low-capacity, 109 total. Accept counts (stock, six, event, empirical total, empirical premium): natural (36,51,51,50,52); low-capacity (36,52,52,54,57).

| Next 96 plus current receipts, small fixed diagnostic | Natural raw difference | Natural after largest-case exclusion | Low-cap raw difference | Low-cap after largest-case exclusion |
|--|--:|--:|--:|--:|
| Event release − original | +395,578 | +151,620 | +430,247 | **−1,247,414** |
| Event release − existing six-time release | 0 | 0 | 0 | 0 |
| Premium history − original | +349,618 | +105,660 | +681,775 | **−995,886** |
| Premium history − all-history control | +178,773 | **−45,960** | +613,485 | **0** |

The continuous event integration agrees with the six-release control on **every** eligible decision. Adding empirically higher-density competition changes very few decisions vs total demand; its low-cap vs total benefit is concentrated in one input, and a separate low-cap input had a worst single decision deterioration −1,296,132 vs original. Even standalone six-release appears cleaner in the small natural group but violates the crowded robustness criterion. No coefficient search on results, no whole-solve time trial, no independent gate, no authentic replay. Preserve the existing best.

## Reproduce

Build the official gen/tester linked above into build/gen and build/tester (archive SHA256 4a602b749a31f570f797c4b454479c7b9a6e31b25714a83ef7b05cbb287c1069). Use C++23; no other flags required.

```bash
mkdir -p build run
g++ -std=c++23 src/incumbent.cpp -o build/incumbent
g++ -std=c++23 src/replay_fast.cpp -o build/replay-fast
g++ -std=c++23 tests/lease-opportunity.cpp -o build/lease-unit
./build/lease-unit
g++ -std=c++23 src/admission-probe.cpp -o build/admission-probe
python3 src/make_capture_admission.py
python3 src/fresh.py run/admission-natural --count 4
python3 src/fresh.py run/admission-lowcap --stress --count 4
for c in admission-natural admission-lowcap; do
  python3 src/capture-admission.py "run/$c" "run/$c-states"
  python3 src/measure_admission.py "run/$c-states" "run/$c-fixed.csv"
done
```

Incumbent captures vary with its official wall clock. The archive contains this fixed run's present-only fixtures and separate evaluation-only actual successor rows. To reproduce those exact rows, extract it under run and copy the corresponding results/$c-states.csv to run/$c-states/states.csv. Call the selector with the .state only (as the driver does), and never provide the .future to the selector. There were no external submissions.
