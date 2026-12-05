# GitHub publication notes

This tree is prepared for a source-only publication. Before pushing it to a public
repository, review the upstream libfprint license and every downstream file's
copyright terms; the downstream changes do not grant rights to vendor firmware.

## Files that must stay private

- `libfprint/drivers/ft9338-firmware.inc` is a generated, proprietary firmware
  include and is intentionally absent from the source bundle. The local
  importer only accepts the documented firmware payload. Do not commit the
  raw payload or generated include without written redistribution permission.
- The locally built `.deb` embeds that firmware in the driver library. It is
  not part of this source bundle and must not be attached to a public release
  unless redistribution is authorized.
- Personal fingerprint templates, probe dumps, enrollment data, and device logs
  are biometric data; none belong in source control or issue attachments. The
  only fingerprint images in the upstream tree are the NIST examples in
  `examples/prints/README` (public domain).

## Checks before publishing

1. Confirm the GitHub checkout excludes the firmware include and any local
   build, package, probe, or enrollment artifacts.
2. Run `git diff --check`, the standalone matcher test, and the project's
   applicable build/tests after restoring authorized local firmware.
3. Keep the hardware-specific claims in README/docs distinct from measured
   results. The v2 descriptor serialization is covered by synthetic tests;
   the v2 package has not been installed on the device, and a real GDM
   touch-to-login timing comparison is not yet available.
4. Review the license and firmware-distribution restrictions before creating
   a release or uploading binary artifacts.
