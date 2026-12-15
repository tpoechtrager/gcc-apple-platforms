#!/usr/bin/env python3
"""Find the SDK for an architecture: find-sdk.py <sdk dir> <SDK name prefix> <arch>

Prints the path and the version of the newest SDK in <sdk dir> whose name starts with the prefix
(iPhoneOS, WatchOS, AppleTVSimulator, ...) and whose libSystem has the architecture. libSystem is
a .tbd file (archs: or targets:) or, in old SDKs, a Mach-O stub. For arm64, arm64e counts too:
libSystem of iPhoneOS 27.3 lists only arm64e and arm64e.x1, and ld64 links arm64 against it.
"""

import json
import os
import re
import struct
import sys

# (cputype, cpusubtype) of the Mach-O stubs of old SDKs.
MACHO_ARCHS = {
    (12, 6): "armv6",
    (12, 9): "armv7",
    (12, 11): "armv7s",
    (12, 12): "armv7k",
    (0x0100000C, 0): "arm64",
    (0x0100000C, 2): "arm64e",
    (0x0200000C, 1): "arm64_32",
}


def macho_archs(d):
    magic = struct.unpack_from(">I", d, 0)[0]
    if magic == 0xCAFEBABE:
        n = struct.unpack_from(">I", d, 4)[0]
        return {MACHO_ARCHS.get(struct.unpack_from(">II", d, 8 + 20 * i)) for i in range(n)}
    if struct.unpack_from("<I", d, 0)[0] in (0xFEEDFACE, 0xFEEDFACF):
        cpu, sub = struct.unpack_from("<II", d, 4)
        return {MACHO_ARCHS.get((cpu, sub & 0xFFFFFF))}
    return set()


def tbd_archs(t):
    names = []
    for m in re.finditer(r"(?:archs|targets):\s*\[([^\]]*)\]", t):
        names += m.group(1).replace("\n", " ").split(",")
    names += re.findall(r'"target"\s*:\s*"([^"]+)"', t)
    return {n.strip().split("-")[0] for n in names if n.strip()}


def sdk_archs(sdk):
    for name in ("libSystem.B.tbd", "libSystem.tbd", "libSystem.B.dylib", "libSystem.dylib"):
        p = os.path.join(sdk, "usr", "lib", name)
        if os.path.exists(p):
            d = open(p, "rb").read()
            return tbd_archs(d.decode("utf-8", "replace")) if p.endswith(".tbd") else macho_archs(d)
    return set()


def sdk_version(sdk, prefix):
    m = re.match(re.escape(prefix) + r"(\d+(?:\.\d+)*)\.sdk$", os.path.basename(sdk))
    if m:
        return m.group(1)
    p = os.path.join(sdk, "SDKSettings.json")
    if os.path.exists(p):
        return json.load(open(p)).get("Version", "")
    p = os.path.join(sdk, "SDKSettings.plist")
    if os.path.exists(p):
        m = re.search(rb"<key>Version</key>\s*<string>([^<]+)</string>", open(p, "rb").read())
        if m:
            return m.group(1).decode()
    return ""


def has_arch(archs, arch):
    if arch == "arm64":
        return any(a == "arm64" or a == "arm64e" or a.startswith("arm64e.") for a in archs)
    return arch in archs


def main():
    sdkdir, prefix, arch = sys.argv[1:4]
    found = []
    for name in sorted(os.listdir(sdkdir)) if os.path.isdir(sdkdir) else []:
        sdk = os.path.join(sdkdir, name)
        if (
            not name.startswith(prefix)
            or not name.endswith(".sdk")
            or not re.match(re.escape(prefix) + r"[\d.]*\.sdk$", name)
        ):
            continue
        if has_arch(sdk_archs(sdk), arch):
            v = sdk_version(sdk, prefix)
            found.append((tuple(int(x) for x in v.split(".") if x.isdigit()), sdk, v))
    if not found:
        sys.stderr.write("no %s SDK with %s in %s\n" % (prefix, arch, sdkdir))
        return 1
    _, sdk, v = max(found)
    print("%s\t%s" % (sdk, v))
    return 0


if __name__ == "__main__":
    sys.exit(main())
