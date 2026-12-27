# lotus status

The dated log of what was tried on hardware, oldest first: the firmware
commit, what was tried and what happened, with links to the captures in
[bench/](bench/MANIFEST.md).

- 2026-12-27: started from flowerbox v0.1.0-4-gc345d7b (passthrough).
- 2026-12-27 12:23, a527461 (the untouched passthrough), flashed over J7 in
  place of perennial 1.0.0, standard setup, no amp. `make test`: 22 passed;
  gain +0.20 dB, THD 0.07%, noise 0.21 mV rms
  ([results](bench/2026-12-27-1223-test-results.csv), [manifest](bench/MANIFEST.md)).
