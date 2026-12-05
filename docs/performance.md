# Verification performance

## What the optimization changes

Verification captures one probe frame, then matches it against the enrolled
frames. Before v2.3, the matcher recomputed descriptors for every template
frame on every verification. New enrollments now save their nine extracted
feature sets in a portable v2 template record. Verification extracts the
probe once and reuses the enrolled descriptors, even after fprintd restarts.
The score and acceptance threshold are unchanged.

Old v1 enrollment records remain compatible. Until they are re-enrolled, the
driver uses a byte-exact cache of their raw frames for the lifetime of the
`FpDevice` object; its first verify after a restart still extracts all nine
template frames. Re-enroll an existing finger once to persist v2 descriptors.
Cached/decoded descriptors, template frames, and temporary enrollment buffers
are wiped when released; treat the expanded print record as biometric data.

## Timing bounds already known

- Finger polling is 50 ms; contact confirmation is two samples, 60 ms apart.
- A 7,752-byte capture takes about 62 ms of wire time at 1 MHz.
- A suspended sensor may need up to 20 empty 50 ms polls (about 1 s) before
  the soft-wake sequence.
- PAM's 10-second timeout is the fingerprint attempt/fallback limit, not the
  processing time after a successful capture.

These are protocol/source estimates, not an end-to-end measurement of a
successful GDM login. The optimization removes nine template feature
extractions but its wall-clock gain has not been measured on the device. Use a
local `time fprintd-verify` run for a real measurement, and do not enable
`FP_DEBUG_TRANSFER` because it may log biometric SPI buffers.

## Regression test

`tests/fte7001/matcher-test.c` uses synthetic textures only. It checks that
v2 descriptor serialization preserves exact match scores, truncated data is
rejected, cached/uncached scores are identical, and changed v1 template bytes
invalidate the fallback cache.
