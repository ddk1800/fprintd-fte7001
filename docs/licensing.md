# Licensing and redistribution

The existing repository-level `LICENSE` is the GNU GPL version 3. This tree
also contains upstream libfprint v1.94.10 sources, whose project metadata and
upstream license notice identify the library as LGPL-2.1-or-later; `COPYING`
contains the upstream LGPL text. Retain both notices and do not treat this
repository-level file as relicensing upstream files.

The FTE7001 firmware is a separate proprietary component, is not covered by
either license, and is omitted from the public source bundle and Debian
package. The local extraction utility and firmware-free `.deb` do not grant
redistribution rights for the firmware.

The NIST example fingerprint images under `examples/prints/` are documented by
the upstream README there as public domain. They are unrelated to any personal
enrollment or device captures.
