The first post-copy verification compared Python tuples in ordered_slots directly
to the arrays read back from JSON. Normalizing only the verifier's in-memory
representation fixes that comparison. There was no difference in the saved
decision, raw reports, frozen series, stage hashes, or ordering. Reproduced from
the copied readback JSON (python3 -B tools/verify_saved.py) only; neither the six
payloads nor the original one-shot runner was reopened.
