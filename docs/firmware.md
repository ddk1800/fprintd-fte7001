# Firmware provisioning and redistribution

The FT9338 requires a proprietary 14,136-byte RAM firmware image on cold boot.
The image is **not covered by the repository's LGPL license** and is excluded
from both the source bundle and Debian package. Do not publish the image or a
package containing it unless you have explicit redistribution permission from
its copyright holder.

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
match; it refuses to emit data if no exact match is found. The PowerShell
command above writes a raw image to `%TEMP%`; copy it to Linux if Windows is
currently running. Alternatively, mount the Windows volume read-only on Linux
and use the packaged utility directly against the DriverStore directory or the
previously extracted raw image:

```sh
sudo fte7001-extract-firmware /path/to/driver-directory-or-image.bin \
  --output /usr/share/fprintd-fte7001/ft9338-firmware.bin
```

Keep the extracted file private. The extraction procedure does not grant
redistribution rights; see `docs/licensing.md`.

## Firmware loading behavior

The driver binary and Debian package are built without firmware. On a cold
sensor boot, the driver reads
`/usr/share/fprintd-fte7001/ft9338-firmware.bin`, then checks its exact size
and SHA-256 before uploading. If the file is absent or invalid, the cold
initialization fails without uploading unknown data. A sensor that already has
firmware in volatile RAM may take the warm path without reading the file.

The file is not copied into the repository. If you cannot lawfully obtain or
use the exact image, do not provision it. The source and package builds do not
require or include the firmware.
