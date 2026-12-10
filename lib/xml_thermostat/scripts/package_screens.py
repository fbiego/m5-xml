#!/usr/bin/env python3
"""Build runtime screen packages and a catalog from this LVGL Pro project."""

import argparse
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET


PROJECT = Path(__file__).resolve().parents[1]
SCREENS = PROJECT / "screens"
SKIP = {"screen_default", "screen_selector"}
ASSET_GROUPS = ("fonts", "images")
IDENTIFIER = re.compile(r"[A-Za-z_][A-Za-z_0-9]*")


def read_xml(path):
    try:
        return ET.parse(path).getroot()
    except ET.ParseError as error:
        raise ValueError(f"{path}: {error}") from error


def discover(directory, tag):
    documents = {}
    for path in sorted(directory.rglob("*.xml")):
        if tag == "screen" and path.stem in SKIP:
            continue
        root = read_xml(path)
        if root.tag != tag:
            continue
        if path.stem in documents:
            raise ValueError(f"Duplicate {tag} name: {path.stem}")
        documents[path.stem] = (path, root)
    return documents


def definitions(root, section, target):
    items = {}
    for block in root.findall(section):
        targets = block.get("if_target")
        if targets is not None and target not in targets.split("|"):
            continue
        for element in block:
            if name := element.get("name"):
                items.setdefault(name, element)
    return items


def references(value):
    if value.startswith("{") and value.endswith("}"):
        yield from IDENTIFIER.findall(value)
    else:
        yield value.removeprefix("#").removeprefix("$")


def used_assets(screen, globals_xml, components, target):
    sections = (*ASSET_GROUPS, "styles", "consts", "subjects")
    shared = {section: definitions(globals_xml, section, target) for section in sections}
    used = {group: {} for group in ASSET_GROUPS}
    visited = set()

    def visit(document):
        local = {section: definitions(document, section, target) for section in sections}
        local["props"] = {
            prop.attrib["name"]: prop for prop in document.findall("./api/prop")
            if prop.get("name") and prop.get("default") is not None
        }
        scope = {section: shared.get(section, {}) | items for section, items in local.items()}

        def use(name):
            for group in ASSET_GROUPS:
                asset = scope[group].get(name)
                if asset is None:
                    continue
                if name in used[group]:
                    if used[group][name] is not asset:
                        raise ValueError(f"Conflicting definitions for {name}")
                    continue
                used[group][name] = asset
                if group == "fonts" and (fallback := asset.get("lv_fallback")):
                    use(fallback.removesuffix("_data"))
            for section in ("styles", "consts", "subjects", "props"):
                definition = scope[section].get(name)
                if definition is not None:
                    scan(definition)

        def scan(element):
            if element in visited:
                return
            visited.add(element)

            component_name = element.get("extends") if element.tag == "view" else element.tag
            if component_name in components:
                visit(components[component_name][1])

            for key, value in element.attrib.items():
                if key in {"name", "text"} and not value.startswith(("{", "$", "#")):
                    if key != "name" or element.tag not in {"style", "bind_style"}:
                        continue
                for name in references(value):
                    use(name)
            for child in element:
                scan(child)

        for view in document.findall("view"):
            targets = view.get("if_target")
            if targets is None or target in targets.split("|"):
                scan(view)
                break

    visit(screen)
    return used


def asset_path(name):
    if not IDENTIFIER.fullmatch(name):
        raise ValueError(f"Invalid asset name: {name}")
    return Path(f"{name}.bin")


def convert_asset(group, name, asset, destination, font_converter):
    source = PROJECT / asset.attrib["src_path"]
    if source.suffix.lower() == ".bin":
        shutil.copyfile(source, destination)
        return

    if group == "images":
        if source.suffix.lower() != ".png":
            raise ValueError(f"{name}: expected a PNG or LVGL .bin image at {source}")
        color_format = asset.get("color_format", "argb8888").upper()
        command = [
            sys.executable, str(PROJECT / "scripts" / "LVGLImage.py"),
            "--ofmt", "BIN", "--cf", color_format, "--name", name,
            "--output", str(destination.parent), str(source),
        ]
    else:
        if asset.tag != "bin":
            raise ValueError(f"{name}: expected a <bin> font")
        if font_converter is None:
            raise ValueError("Install lv_font_conv or pass --font-converter PATH")
        command = [
            font_converter, "--format", "bin", "--no-compress",
            "--font", str(source), "--size", asset.attrib["size"],
            "--bpp", asset.attrib["bpp"], "--range", asset.get("range", "0x20-0x7F"),
            "--output", str(destination),
        ]
        if symbols := asset.get("symbols"):
            command.extend(("--symbols", symbols))
    subprocess.run(command, check=True, stdout=subprocess.DEVNULL)
    if not destination.is_file() or destination.stat().st_size == 0:
        raise ValueError(f"Converter did not produce {destination.name}")


def json_bytes(value):
    return (json.dumps(value, indent=2, ensure_ascii=False) + "\n").encode("utf-8")


def previous_assets(folder):
    manifest = folder / "manifest.json"
    if not manifest.exists():
        return set()
    data = json.loads(manifest.read_text(encoding="utf-8"))
    paths = set()
    for group in ASSET_GROUPS:
        for asset in data.get(group, []):
            if isinstance(asset, str):
                path = asset_path(Path(asset).stem)
                if asset == path.as_posix():
                    paths.add(path)
                continue

            # Read earlier manifests so existing output can be regenerated in place.
            path = asset_path(asset["name"])
            for candidate in (path, Path(group) / path):
                if asset["file"] == candidate.as_posix():
                    paths.add(candidate)
    return paths


def stage_package(stage, folder, source, assets, font_converter):
    stage.mkdir()
    manifest = {
        "name": source.stem.removeprefix("screen_").replace("_", " ").title(),
        "total_size": 0,
        "fonts": [],
        "images": [],
        "entry": source.name,
    }
    old_assets = previous_assets(folder)
    staged = set()
    for group in ASSET_GROUPS:
        for name, definition in sorted(assets[group].items()):
            path = asset_path(name)
            if path in staged:
                raise ValueError(f"{source}: a font and an image both use the name {name}")
            if (folder / path).exists() and path not in old_assets:
                raise ValueError(f"Asset already exists outside the current manifest: {folder / path}")
            destination = stage / path
            convert_asset(group, name, definition, destination, font_converter)
            manifest[group].append(path.as_posix())
            staged.add(path)

    if source != folder / source.name:
        shutil.copyfile(source, stage / source.name)
        staged.add(Path(source.name))
    obsolete = old_assets - staged
    for suffix in (".c", ".h"):
        generated = Path(f"{source.stem}_gen{suffix}")
        if (folder / generated).is_file():
            obsolete.add(generated)
    replaced = staged | obsolete | {Path("manifest.json")}
    existing_size = sum(
        path.stat().st_size for path in folder.rglob("*")
        if path.is_file() and path.relative_to(folder) not in replaced
    )
    payload_size = existing_size + sum((stage / path).stat().st_size for path in staged)
    # Include the manifest itself. Its length can grow when the total gains a digit.
    while True:
        contents = json_bytes(manifest)
        total = payload_size + len(contents)
        if total == manifest["total_size"]:
            break
        manifest["total_size"] = total
    (stage / "manifest.json").write_bytes(contents)
    return manifest, staged, obsolete


def package(output, target, font_converter):
    if output != SCREENS and SCREENS in output.parents:
        raise ValueError("Choose the source screens root or an output outside it")
    screens = discover(SCREENS, "screen")
    components = discover(PROJECT / "components", "component")
    globals_xml = read_xml(PROJECT / "globals.xml")
    output.mkdir(parents=True, exist_ok=True)

    with TemporaryDirectory(prefix=".package-screens-", dir=output) as temp:
        work = Path(temp)
        catalog = []
        packages = []
        for name, (source, screen) in screens.items():
            if output == SCREENS and source.parent.name != name:
                raise ValueError(f"{source}: use --output for screens without a matching source folder")
            folder = source.parent if output == SCREENS else output / name
            directory = folder.relative_to(output)
            stage = work / name
            assets = used_assets(screen, globals_xml, components, target)
            manifest, staged, obsolete = stage_package(stage, folder, source, assets, font_converter)
            catalog.append({
                "name": manifest["name"],
                "total_size": manifest["total_size"],
                "manifest": (directory / "manifest.json").as_posix(),
            })
            packages.append((stage, folder, staged, obsolete))

        for stage, folder, staged, obsolete in packages:
            for path in sorted(staged):
                destination = folder / path
                destination.parent.mkdir(parents=True, exist_ok=True)
                (stage / path).replace(destination)
            for path in sorted(obsolete):
                (folder / path).unlink(missing_ok=True)
            for directory in {folder / path.parent for path in obsolete if path.parent != Path(".")}:
                if directory.is_dir() and not directory.is_symlink() and not any(directory.iterdir()):
                    directory.rmdir()
            folder.mkdir(parents=True, exist_ok=True)
            (stage / "manifest.json").replace(folder / "manifest.json")

        index = work / "index.json"
        index.write_bytes(json_bytes({"screens": catalog}))
        index.replace(output / "index.json")
    print(f"Packaged {len(catalog)} screen(s) in {output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=SCREENS, help="Output root (default: screens/)")
    parser.add_argument("--target", help="LVGL target name (default: first project target)")
    parser.add_argument("--font-converter", default=shutil.which("lv_font_conv"),
                        help="Path to lv_font_conv (default: search PATH)")
    args = parser.parse_args()

    try:
        targets = [target.attrib["name"] for target in read_xml(PROJECT / "project.xml").findall("./targets/target")]
        target = args.target or next(iter(targets), None)
        if target is not None and target not in targets:
            raise ValueError(f"Unknown target: {target}")
        package(args.output.resolve(), target, args.font_converter)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"package_screens: {error}\n")


if __name__ == "__main__":
    main()
