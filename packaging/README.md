# One-Mix3 Pro Debian package

`build-deb.sh` creates an amd64 `.deb` for Ubuntu 24.04 with the custom
libfprint driver, a private libgpiod runtime, fprintd systemd drop-in, a
Windows-DriverStore firmware extraction utility, spidev buffer configuration,
and persistent SPI binding service. It does not replace Ubuntu's system
libfprint package or touch enrolled prints.

The `.deb` and its driver binary do not contain the proprietary FT9338 firmware.
After installing the package, provision the firmware locally from the Windows
DriverStore (the Windows volume may be mounted read-only):

```sh
sudo fte7001-extract-firmware \
  /media/$USER/Windows/Windows/System32/DriverStore/FileRepository/<driver-package> \
  --output /usr/share/fprintd-fte7001/ft9338-firmware.bin
```

The utility accepts only the expected 14,136-byte image and SHA-256. Keep the
extracted file private; the package does not grant redistribution rights.
The GitHub Actions workflow builds the same firmware-free `.deb` and uploads it
as an artifact.

## Build

Configure and compile libfprint without provisioning or embedding the firmware:

```sh
meson setup build -Ddrivers=fte7001 -Dudev_rules=disabled \
  -Dintrospection=false -Ddoc=false --prefix=/usr
ninja -C build
GPIOD_LIB=/path/to/libgpiod.so.3.1.2 BUILD_DIR=build VERSION=2.3-2 \
  OUT_DIR=dist packaging/build-deb.sh
```

`GPIOD_LIB` must point to a compatible libgpiod 2.x shared library. The
build script refuses non-amd64 hosts and missing inputs. It uses
`dpkg-deb --root-owner-group`, so root access is not needed to build.

## Install and test

This package is built for the One-Mix3 Pro DMI profile and the Ubuntu 24.04
amd64 ABI. Review the package before installation:

```sh
dpkg-deb --info dist/fprintd-fte7001_2.3-2_amd64.deb
dpkg-deb --contents dist/fprintd-fte7001_2.3-2_amd64.deb
```

Install locally with `sudo dpkg -i ...`, then provision the firmware using the
packaged utility before the next cold sensor initialization. Reboot so the
spidev module loads with the packaged `bufsiz=32768` setting. After reboot, verify
`/sys/module/spidev/parameters/bufsiz`, the SPI driver symlink, and
`fprintd-enroll`/`fprintd-verify`. Existing fingerprints are not deleted.

New enrollments use v2 records with saved descriptors. Existing v1 records
continue to verify through the legacy fallback; to get the cold-start matcher
optimization for an existing finger, re-enroll it manually after installing
the package. No automatic print migration or deletion is performed.

Removal disables the binding service; its stop helper clears the override and
allows an installed kernel driver to bind again. The package does not run
fingerprint enrollment during installation or removal.
