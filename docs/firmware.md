# Firmware provisioning and redistribution

The FT9338 requires a proprietary 14,136-byte RAM firmware image on cold boot.
The image is **not covered by the repository's LGPL license** and is excluded
from the GitHub-prepared source bundle. Do not publish the image, generated
`ft9338-firmware.inc`, or a Debian package containing it unless you have
explicit redistribution permission from its copyright holder.

A local build requires an authorized raw payload. The importer accepts only
the known image size and SHA-256, then creates the ignored local include file:

```sh
python3 scripts/import-fte7001-firmware.py /path/to/authorized-ft9338.bin
```

The raw input is not copied into the repository. Treat both the input and the
generated include as proprietary firmware. If you cannot lawfully obtain or
use the exact image, do not build or install this driver. The local `.deb`
produced for the device owner is a separate artifact and is not part of the
source publication archive.
