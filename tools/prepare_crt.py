"""Prepare pinned CRT build inputs in a dedicated directory outside the checkout.

Run with --output DIR to fetch the original sources once. Existing directories
are only verified, never overwritten. Add --check for offline verification.
"""

import argparse
import hashlib
import io
import os
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from tempfile import TemporaryDirectory
from urllib.request import urlopen
from zipfile import ZipFile


RELEASE = "20260927"
PRESET_URL = (
    "https://github.com/RetroCrisis/Retro-Crisis-GDV-NTSC/releases/download/"
    f"{RELEASE}/Retro.Crisis.GDV-NTSC.2026.09.27.zip"
)
PRESET_SHA256 = "97f8ac5b046efcbd63323a9544c03255cc0443607b0b0d80e7c904dc949f33e7"
LICENSE_URL = (
    "https://raw.githubusercontent.com/RetroCrisis/Retro-Crisis-GDV-NTSC/"
    "9b955e36c7df3e280c3b43ecc7dceb1b2ee8e252/LICENSE"
)
LICENSE_FILE = "licenses/Retro-Crisis-GDV-NTSC.txt"
LICENSE_SHA256 = "3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986"
GUEST_COMMIT = "3f4b8a3570d77de3f954effe053f62e855350885"
GUEST_ROOT = "crt/shaders/guest/"
GUEST_URL = f"https://raw.githubusercontent.com/libretro/slang-shaders/{GUEST_COMMIT}/{GUEST_ROOT}"
SOURCES_FILE = "licenses/CRT-SOURCES.txt"
SOURCES = """OptiDrive CRT build inputs
=========================

Retro Crisis GDV-NTSC, DOS Flat presets, release 20260927
https://github.com/RetroCrisis/Retro-Crisis-GDV-NTSC/releases/tag/20260927
The original GPL version 3 license is in Retro-Crisis-GDV-NTSC.txt.

Guest Advanced NTSC, shader passes and lookup textures
https://github.com/libretro/slang-shaders/tree/{GUEST_COMMIT}/crt/shaders/guest
The files under shaders_slang are original inputs with their notices intact.
The Guest passes credit guest(r), Dr. Venom and other contributors. The
NTSC-Adaptive passes credit Themaister's NTSC shader. See individual source
files for the copyright notices and license terms that accompany them.

The OptiDrive build helper tools/prepare_crt.py records the download URLs,
revisions and SHA-256 checksums needed to reproduce this source set.
""".format(GUEST_COMMIT=GUEST_COMMIT).encode("utf-8")

# These allowlists define all disk paths. Never extract arbitrary archive members
# or follow a reference from a downloaded preset to locate a new dependency.
PRESETS = {
    "1080p Flat/RC GDV-NTSC - DOS - High Res - Clean.slangp": "220b59877a74850fb3992fe56fceea01e23d7d086a9787382217c80338f8344d",
    "1080p Flat/RC GDV-NTSC - DOS - High Res - Dirty.slangp": "da8154f569085976516849a3a70787a98a49f2d8251e137f985b361fadfcf62c",
    "1080p Flat/RC GDV-NTSC - DOS - Low Res - Clean.slangp": "f4928c93d7daa8adb50bf1c7547772752489d03868113998f0817e6a602954db",
    "1080p Flat/RC GDV-NTSC - DOS - Low Res - Dirty.slangp": "4384907a26ef216b91acb7543819959ae1ec551bb69179fdfe53808b99c4d7f7",
    "1440p Flat/RC GDV-NTSC - DOS - High Res - Clean.slangp": "21c6b196c96743afbf94eb35b08fdd10192d6bb9f61ff597e8306addcb9f4426",
    "1440p Flat/RC GDV-NTSC - DOS - High Res - Dirty.slangp": "caf13b66d82573cc10e4680bace9be45cfd288a5bb480d2499c092359241f898",
    "1440p Flat/RC GDV-NTSC - DOS - Low Res - Clean.slangp": "db0b1261d985ec2a50f2bccba9ff31f9d257a2d5356ee1689e79a32046c9d140",
    "1440p Flat/RC GDV-NTSC - DOS - Low Res - Dirty.slangp": "1c538bfd2eefa09aa67337be2477ec1635bfae4385863396592746a212d2028f",
    "4K Flat/RC GDV-NTSC - DOS - High Res - Clean.slangp": "1e5d4f85e9c849904f7eb9c7aa799438ca4f0e4a8318d0812f116026ce94d215",
    "4K Flat/RC GDV-NTSC - DOS - High Res - Dirty.slangp": "4ff4cb0d9a5f2512629582e2c98a1e5afcce93ad88601222b24cf3b9a5c5d527",
    "4K Flat/RC GDV-NTSC - DOS - Low Res - Clean.slangp": "e5ac3693804750972b2e89f1ad30c02acbd2c13379a56379071644ac863048f3",
    "4K Flat/RC GDV-NTSC - DOS - Low Res - Dirty.slangp": "56dcb9ffbaf85db549b9a0f153f6a384e35db154e345f90dd9b5befa7172118e",
}
GUEST = {
    "advanced/afterglow0.slang": "7a53266418477402d00ae20848142fc5db795befc25e5870edcb03b28d0dbafd",
    "advanced/avg-lum-ntsc.slang": "30d27513e322a7c82654f7c70b2a7a34eaeff554761e40cba7756b8f4068cbb4",
    "advanced/bloom_vertical.slang": "e7992b156937ce826572ae72e7e379d4e548b1de8315d82c4de625ba5f9e8b6b",
    "advanced/crt-guest-advanced-ntsc-pass1.slang": "d499fad2c65b03c36a3057e1efc8e74d9d9aa67edf72ca23ac18c992453cee64",
    "advanced/crt-guest-advanced-ntsc-pass2.slang": "b094a856579913a5207dba2a4d449ba764d523bb58fd3c8c6e5be5a6fc35ccf8",
    "advanced/custom-fast-sharpen.slang": "ef91e3d4f564a8fe4f097aaaec46c0611867ba2e122b180c9355c8a9a41810b8",
    "advanced/deconvergence-ntsc.slang": "93326a53f688c31f01d740f50bd5de0efabb96e952edb27631c7d86e826c9ef0",
    "advanced/gaussian_vertical.slang": "869e6d0eb1b630ab8e5b3ff9868df3cf9a7a6ba33d768dcc9ecc0ea93b36b359",
    "advanced/linearize-ntsc.slang": "25708f1e8067dabe30c72823689568123698ac0674c6e1aad5278bb521391174",
    "advanced/lut/inv-trinitron-lut.png": "2acb6633e4dede7f36e3e62b7aa9d0ed76ecfbc5cb7ed7f3f8813dddec0e9145",
    "advanced/lut/nec-lut.png": "86ec3d2e21138845cb73500e915425582b991e173a4149fa192a62d798382b59",
    "advanced/lut/ntsc-lut.png": "a23ae9d27d6d5f9073d4a84678187f54758b329387c47686294ea979dcde6d03",
    "advanced/lut/trinitron-lut.png": "bcc8c237eb39ed2a632554959cb4c5e0dd52b59a4922745b46b7525fc6b6b61a",
    "advanced/ntsc/ntsc-pass1.slang": "31788bb4b9929e66ed656ff4b32bb419dec744263f4f4ac7c989ca300481fbc3",
    "advanced/ntsc/ntsc-pass2.slang": "572cb5da08482742ba849b04f65f2ce4bbde8bba495213e7c2e9069582ba2aaa",
    "advanced/ntsc/ntsc-pass3.slang": "1b8f9c6bd9738355498155e49be6491ff7b6ab7e436994974bbdeea4163d9a6b",
    "advanced/pre-shaders-afterglow.slang": "1c4e57ff95acc881d761d95196fce8e3000701750868187907c4cffad5c6d4b7",
    "advanced/stock.slang": "fa7d346e3706a351aa77dc8e77bd049b8bfde635baf4376fedcf81f38d9a4008",
    "hd/bloom_horizontal.slang": "417824f3056a57067ad57b6bb973aa321450fd3033f5c39b375d1e478e2bb074",
    "hd/gaussian_horizontal.slang": "a74c7251b0cd71092611b2b696fd737e9f635525dbce7d8b5da10a664af1f225",
}


def verify(data, expected, name):
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"SHA-256 mismatch for {name}")
    return data


def download(url, expected):
    with urlopen(url, timeout=45) as response:
        # All pinned responses are smaller than 400 KiB.
        data = response.read(512 * 1024)
    return verify(data, expected, url)


def fetch_inputs():
    archive = download(PRESET_URL, PRESET_SHA256)
    files = {LICENSE_FILE: download(LICENSE_URL, LICENSE_SHA256), SOURCES_FILE: SOURCES}
    with ZipFile(io.BytesIO(archive)) as source:
        for name, digest in PRESETS.items():
            entry = "retro crisis/" + name
            files["shaders_slang/" + entry] = verify(source.read(entry), digest, entry)

    with ThreadPoolExecutor(max_workers=8) as pool:
        pending = {
            "shaders_slang/" + GUEST_ROOT + name: pool.submit(download, GUEST_URL + name, digest)
            for name, digest in GUEST.items()
        }
        files.update((path, task.result()) for path, task in pending.items())
    return files


def verify_assets(directory):
    """Return the exact bytes verified for this build, keyed by manifest name."""
    expected = {LICENSE_FILE: LICENSE_SHA256, SOURCES_FILE: hashlib.sha256(SOURCES).hexdigest()}
    expected.update(("shaders_slang/retro crisis/" + k, v) for k, v in PRESETS.items())
    expected.update(("shaders_slang/" + GUEST_ROOT + k, v) for k, v in GUEST.items())
    directory = Path(directory).resolve(strict=True)
    verified = {}
    for name, digest in expected.items():
        path = directory / name
        if path.resolve(strict=True) != path or not path.is_file():
            raise ValueError(f"Expected a regular file for {name}")
        with path.open("rb") as stream:
            data = stream.read(512 * 1024 + 1)
        if len(data) > 512 * 1024:
            raise ValueError(f"Oversized CRT input for {name}")
        verified[name] = verify(data, digest, name)
    return verified


def prepare(directory):
    if os.path.lexists(directory):
        verify_assets(directory)
        return

    # Publish only a complete download. The archive itself stays in memory.
    files = fetch_inputs()
    directory.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=directory.parent) as temp:
        staging = Path(temp) / "assets"
        for name, data in files.items():
            path = staging / name
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as stream:
                stream.write(data)
        verify_assets(staging)
        staging.rename(directory)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path, help="directory for the pinned CRT sources")
    parser.add_argument("--check", action="store_true", help="only verify existing files offline")
    args = parser.parse_args()
    try:
        if args.check:
            verify_assets(args.output)
        else:
            prepare(args.output)
    except (OSError, ValueError, KeyError) as error:
        parser.exit(1, f"CRT source preparation failed: {error}\n")
    print(f"Verified {len(PRESETS)} Retro Crisis presets, {len(GUEST)} shader inputs and notices.")


if __name__ == "__main__":
    main()
