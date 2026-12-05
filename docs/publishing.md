# GitHub publication notes

This tree is prepared for a source-only publication. Before pushing it to a public
repository, review the upstream libfprint license and every downstream file's
copyright terms; the downstream changes do not grant rights to vendor firmware.

## Files that must stay private

- The proprietary FT9338 firmware is intentionally absent from the source tree
  and Debian package. The extraction utility accepts only the documented
  payload size and SHA-256. Do not commit the raw payload or generated local
  runtime firmware file without written redistribution permission.
- GitHub Actions uploads a firmware-free `.deb` artifact. Verify the package
  contents before attaching it to a release; never add a locally provisioned
  firmware file or a package that embeds it without redistribution permission.
- Personal fingerprint templates, probe dumps, enrollment data, and device logs
  are biometric data; none belong in source control or issue attachments. The
  only fingerprint images in the upstream tree are the NIST examples in
  `examples/prints/README` (public domain).

## Checks before publishing

1. Confirm the GitHub checkout excludes local firmware files and any local
   build, package, probe, or enrollment artifacts.
2. Run `git diff --check`, the matcher and firmware-loader tests, and the
   firmware-free build/package workflow.
3. Keep the hardware-specific claims in README/docs distinct from measured
   results. The v2 descriptor serialization is covered by synthetic tests;
   the v2 package has not been installed on the device, and a real GDM
   touch-to-login timing comparison is not yet available.
4. Review the license and firmware-distribution restrictions before creating
   a release or uploading binary artifacts.
