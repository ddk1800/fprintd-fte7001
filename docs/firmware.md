# Firmware provisioning and redistribution

The FT9338 requires a proprietary 14,136-byte RAM firmware image on cold boot.
The image is **not covered by the repository's LGPL license** and is excluded
from the GitHub-prepared source bundle. Do not publish the image, generated
`ft9338-firmware.inc`, or a Debian package containing it unless you have
explicit redistribution permission from its copyright holder.

## Obtain the payload from the installed Windows driver

On the One-Mix3 Pro, the FT9338 payload was found embedded in the installed
UMDF driver under Windows' DriverStore; it is not necessarily installed as a
standalone `.bin` file. Locate the driver package that owns the fingerprint
device (for example, inspect Device Manager's driver details or run
`pnputil /enum-drivers`) and use its corresponding directory under
`C:\Windows\System32\DriverStore\FileRepository`. On the system used to
validate this procedure, the directory was
`winbiodriverspiumdf.inf_amd64_b643f9cb5fa4fac4`; the suffix can differ between
Windows installations.

With Python 3 available and this repository checked out in Windows PowerShell,
list matching package directories, then scan the directory belonging to the
installed device. The extractor looks for the known payload
signature, then accepts a candidate only if its length and SHA-256 match the
expected FT9338 image:

```powershell
Get-ChildItem "$env:windir\System32\DriverStore\FileRepository" -Directory -Filter 'winbiodriverspiumdf.inf_amd64_*' | Select-Object -ExpandProperty FullName
$driverDir = 'C:\Windows\System32\DriverStore\FileRepository\winbiodriverspiumdf.inf_amd64_b643f9cb5fa4fac4'
py -3 scripts\extract-ft9338-firmware.py $driverDir --output "$env:TEMP\ft9338-firmware.bin"
```

If the package directory differs, substitute the actual installed DriverStore
path. The extractor prints the source file and byte offset for each verified
match; it refuses to emit data if no exact match is found. Then provision the
local build include using the existing size/hash-gated importer:

```powershell
py -3 scripts\import-fte7001-firmware.py "$env:TEMP\ft9338-firmware.bin"
Remove-Item "$env:TEMP\ft9338-firmware.bin"
```

Keep the generated `libfprint/drivers/ft9338-firmware.inc` local and do not
commit or distribute the extracted `.bin` file. The extraction procedure does
not grant redistribution rights; see `docs/licensing.md`.

If working from Linux instead, mount the Windows volume read-only and pass the
corresponding DriverStore directory to the same extractor. Do not modify the
Windows volume during inspection.

## Provision a local build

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
