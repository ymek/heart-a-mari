#!/usr/bin/env python3
from __future__ import annotations

import argparse
import shutil
import sys
from pathlib import Path


def copytree(src: Path, dst: Path) -> None:
    if dst.exists():
        shutil.rmtree(dst)
    shutil.copytree(src, dst)


def write_text(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def stage_macos(build_dir: Path, out_dir: Path) -> None:
    bundle = build_dir / "dist" / "heart-a-mari.saver"
    if not bundle.exists():
        raise FileNotFoundError(f"Missing macOS bundle: {bundle}")

    dest = out_dir / "macos"
    dest.mkdir(parents=True, exist_ok=True)
    copytree(bundle, dest / bundle.name)
    write_text(
        dest / "INSTALL.txt",
        "Copy heart-a-mari.saver into ~/Library/Screen Savers/ or /Library/Screen Savers/.\n"
        "Then open System Settings > Screen Saver and select heart-a-mari.\n",
    )


def stage_windows(build_dir: Path, out_dir: Path) -> None:
    candidates = [
        build_dir / "heart-a-mari.scr",
        build_dir / "Release" / "heart-a-mari.scr",
        build_dir / "Debug" / "heart-a-mari.scr",
    ]
    artifact = next((path for path in candidates if path.exists()), None)
    if artifact is None:
        raise FileNotFoundError("Missing Windows .scr artifact in expected build locations")

    dest = out_dir / "windows"
    dest.mkdir(parents=True, exist_ok=True)
    shutil.copy2(artifact, dest / artifact.name)
    write_text(
        dest / "INSTALL.txt",
        "Copy heart-a-mari.scr into %WINDIR%\\System32 (or SysWOW64 for 32-bit compatibility).\n"
        "Open Screen Saver Settings, choose heart-a-mari, then click Settings to configure colors and motion.\n",
    )
    archive_base = out_dir / "heart-a-mari-windows"
    shutil.make_archive(str(archive_base), "zip", root_dir=dest)


def stage_linux(build_dir: Path, out_dir: Path) -> None:
    candidates = [
        build_dir / "heart-a-mari",
        build_dir / "heart-a-mari-linux",
    ]
    artifact = next((path for path in candidates if path.exists()), None)
    if artifact is None:
        raise FileNotFoundError("Missing Linux executable in expected build locations")

    dest = out_dir / "linux"
    bin_dir = dest / "bin"
    share_dir = dest / "share"
    bin_dir.mkdir(parents=True, exist_ok=True)
    share_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(artifact, bin_dir / "heart-a-mari")

    write_text(
        share_dir / "heart-a-mari.desktop",
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=heart-a-mari\n"
        "Exec=heart-a-mari --fullscreen\n"
        "Terminal=false\n"
        "Categories=Screensaver;Graphics;\n",
    )
    write_text(
        share_dir / "heart-a-mari.xscreensaver",
        '"heart-a-mari"  heart-a-mari --window-id %w\\n',
    )
    write_text(
        dest / "INSTALL.txt",
        "Copy bin/heart-a-mari somewhere on PATH, such as ~/.local/bin/.\n"
        "Use share/heart-a-mari.xscreensaver for xscreensaver/XFCE integration or the desktop file as a launcher.\n"
        "GNOME and KDE usually run it best as a fullscreen idle/lock-screen helper rather than a native saver plugin.\n",
    )
    archive_base = out_dir / "heart-a-mari-linux"
    shutil.make_archive(str(archive_base), "gztar", root_dir=dest)


def main() -> int:
    parser = argparse.ArgumentParser(description="Stage heart-a-mari release artifacts")
    parser.add_argument("platform", choices=["macos", "windows", "linux"])
    parser.add_argument("--build-dir", default="build")
    parser.add_argument("--output-dir", default="dist")
    args = parser.parse_args()

    build_dir = Path(args.build_dir).resolve()
    out_dir = Path(args.output_dir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    if args.platform == "macos":
        stage_macos(build_dir, out_dir)
    elif args.platform == "windows":
        stage_windows(build_dir, out_dir)
    else:
        stage_linux(build_dir, out_dir)

    print(f"Staged {args.platform} release artifacts in {out_dir}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
