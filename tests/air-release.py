"""Read-only local preflight for the guides, gallery and release binaries."""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
from urllib.parse import unquote, urlsplit
from zipfile import ZipFile
import os
import json
import re
import struct


ROOT = Path(__file__).resolve().parents[1]
VERSION = re.search(r'#define PULSE_VERSION "([^"]+)"', (ROOT / "src/version.h").read_text()).group(1)
BUILD = ROOT / "build"
RELEASE = BUILD / "release"
SKILL = (
    "skills/airkeep-mcp/SKILL.md",
    "skills/airkeep-mcp/agents/openai.yaml",
    "skills/airkeep-mcp/references/examples.md",
)
PRIVATE = {str(ROOT), str(ROOT).replace("\\", "/")}
for key in ("USERPROFILE", "LOCALAPPDATA", "APPDATA"):
    path = os.environ.get(key, "")
    if len(path) > 5:
        PRIVATE.update((path, path.replace("\\", "/"), path.replace("\\", "\\\\")))


def check(value, explanation):
    if not value:
        raise ValueError(explanation)


def read_public(path):
    data = path.read_bytes()
    folded = data.lower()
    for item in PRIVATE:
        for encoding in ("utf-8", "utf-16-le"):
            check(item.lower().encode(encoding) not in folded, f"Local path in {path.name}")
    return data


def audit_gallery():
    count = 0
    guides = ("events", "explorer", "quickbar", "monitor")
    for view in ("overview", "resources", "wsl", "board", "actions", "diagnostics", "cleanup", "inbox", *guides):
        for theme in ("light", "dark"):
            for lang in ("", "-ru"):
                if view in guides and (theme == "dark") != bool(lang):
                    continue
                name = f"airkeep-{view}-{theme}{lang}.png"
                image = read_public(ROOT / "docs" / name)
                check(image.startswith(b"\x89PNG\r\n\x1a\n"), name)
                check(struct.unpack_from(">II", image, 16) == (1260, 842), name)
                pos = 8
                while pos + 12 <= len(image):
                    size, tag = struct.unpack_from(">I4s", image, pos)
                    check(tag not in {b"eXIf", b"tEXt", b"zTXt", b"iTXt"}, f"Metadata in {name}")
                    pos += 12 + size
                    if tag == b"IEND":
                        break
                check(pos == len(image) and tag == b"IEND", f"Invalid PNG in {name}")
                count += 1
    return count


def audit_demo(demo):
    text = demo.decode("utf-8")
    check(text.count("<iframe") == text.count('sandbox="allow-scripts"') == 1, "Demo isolation")
    check("default-src 'none'" in text and "form-action 'none'" in text, "Demo policy")
    check(all(s not in text for s in ("chrome.webview", "navigator.clipboard", "http://127.0.0.1")),
          "Live bridge in the demo")
    check(not re.search(r"(?:aka_|wpm_)[a-f0-9]{64}", text, re.I), "Check demo credentials")
    encoded = text.split('<script type="application/json" id="resource">', 1)[1].split('</script>', 1)[0]
    frame = json.loads(encoded)
    check(f'"version":"{VERSION}","rehearsal":' in frame, "Refresh the demo for this release")
    for name in ("studio", "inbox", "director", "lookup", "toolbox"):
        script = (ROOT / "src" / (name + ".js")).read_text(encoding="utf-8")
        check(script.replace("navigator.clipboard", "window.noClipboard") in frame, f"Outdated demo code in {name}")


def audit_links():
    files = [ROOT / "README.md", ROOT / "README.ru.md", ROOT / "docs/index.html",
             ROOT / ".github" / f"v{VERSION}.md", *sorted((ROOT / "docs/guides").glob("*.md")),
             *(ROOT / name for name in SKILL)]
    audit_demo(read_public(ROOT / "docs/demo.html"))
    count = 0
    for page in files:
        body = read_public(page).decode("utf-8")
        if page.name in {"preview.md", "preview.ru.md", f"v{VERSION}.md"}:
            check(VERSION in body, f"Version missing from {page.name}")
        check(not re.search(r"(?:gh[pousr]_[a-zA-Z0-9]{32,}|-----BEGIN (?:[A-Z]+ )?PRIVATE KEY-----|github_pat_[A-Za-z0-9_]{50,})", body),
              f"Review potential credential in {page.name}")
        urls = re.findall(r"\]\(([^ )\n]+)\)", body)
        urls += re.findall(r'\b(?:href|src|srcset)="([^"]+)"', body)
        for link in urls:
            target = urlsplit(link)
            if target.scheme:
                check(target.scheme == "https" and target.hostname and not target.username,
                      f"Unsafe link in {page.name}")
                continue
            check(not target.netloc, f"Protocol-relative link in {page.name}")
            if not target.path:
                continue
            path = Path(os.path.normpath(page.parent / unquote(target.path)))
            check(path.is_relative_to(ROOT) and path.is_file(), f"Missing file {link} in {page.name}")
            cursor = ROOT
            for piece in path.relative_to(ROOT).parts:
                check(piece in os.listdir(cursor), f"Filename case in {page.name} for {link}")
                cursor /= piece
            count += 1
    print(f"{len(files)} documents, {count} local targets, {audit_gallery()} metadata-free screens")


def audit_packages():
    names = {"Airkeep-Setup-x64.exe", "Airkeep-Portable-x64.zip"}
    names.update(("Airkeep-MCP-skill.zip", "Airkeep-Demo.zip"))
    manifest = (RELEASE / "SHA256SUMS.txt").read_text(encoding="ascii").splitlines()
    check(len(manifest) == len(names), 'Need one digest per package')
    parsed = {}
    for line in manifest:
        record = re.fullmatch(r"([0-9a-f]{64})  (.+)", line)
        check(record and record[2] in names and record[2] not in parsed, "Unexpected checksum entry")
        parsed[record[2]] = record[1]
    for name in sorted(names):
        check(sha256(read_public(RELEASE / name)).hexdigest() == parsed[name], f"Digest mismatch for {name}")
    exe = read_public(BUILD / "Airkeep.exe")
    helper = read_public(BUILD / "AirkeepService.exe")
    check(helper in exe, "Bundled helper differs from the tested helper")
    action = "--setup-private-copy"
    setup = read_public(ROOT / "packaging/pulse.iss").decode("utf-8-sig")
    # Upgrades retain the legacy EXE path. Explorer can cache its previous
    # icon, so shortcuts need a distinct icon file matching the new binary.
    icon = read_public(BUILD / "pulse.ico")
    identity = "Airkeep.Desktop.Monitor"
    check(f'AppUserModelID: "{identity}"' in setup and
          f'appId[]=L"{identity}"' in (ROOT / "src/notifications.hpp").read_text(encoding="utf-8"),
          "Start shortcut and notification identity must match")
    check(icon[:6] == struct.pack("<HHH", 0, 1, 9), "Missing Airkeep icon sizes")
    for index in range(9):
        size, offset = struct.unpack_from("<II", icon, 14 + index * 16)
        check(size > 0 and offset + size <= len(icon) and icon[offset:offset+size] in exe,
              "Shortcut artwork differs from the application")
    check(r'Source: "..\build\pulse.ico"; DestDir: "{app}"; DestName: "Airkeep.ico"' in setup,
          "Installer must ship the Airkeep shortcut icon")
    for folder in ("userprograms", "userdesktop", "userstartup"):
        label = 'Name: "{' + folder + r'}\Airkeep";'
        check(any(line.startswith(label) and r'IconFilename: "{app}\Airkeep.ico"' in line
                  for line in setup.splitlines()), f"Missing branded shortcut for {folder}")
    check(action.encode("utf-16-le") in exe and ("'" + action + "'") in setup,
          "The installer and executable must agree on the private copy command")
    check("Airkeep Service".encode("utf-16-le") in helper, "Service metadata missing")
    for item in (exe, helper, read_public(RELEASE / "Airkeep-Setup-x64.exe")):
        check(item.startswith(b"MZ") and VERSION.encode("utf-16-le") in item and
              "Airkeep".encode("utf-16-le") in item, "Brand or version mismatch")
    expected = {"Airkeep.exe": exe}
    for path in SKILL:
        expected[path] = read_public(ROOT / path)
        win = path.replace("/", "\\")
        folder = win.rsplit("\\", 1)[0]
        line = f'Source: "..\\{win}"; DestDir: "{{app}}\\{folder}"; Flags: ignoreversion'
        check(setup.splitlines().count(line) == 1, f"Installer skill mismatch for {path}")
    with ZipFile(RELEASE / "Airkeep-Portable-x64.zip") as archive:
        check(sorted(archive.namelist()) == sorted(expected), "Missing, extraneous or duplicate ZIP entries")
        for entry in archive.infolist():
            data = expected[entry.filename]
            check(entry.file_size == len(data) and archive.read(entry) == data,
                  f"Portable content mismatch for {entry.filename}")
    with ZipFile(RELEASE / "Airkeep-MCP-skill.zip") as archive:
        files = {path[len("skills/"):]: expected[path] for path in SKILL}
        check(sorted(archive.namelist()) == sorted(files), "Unexpected standalone skill entries")
        for name, data in files.items():
            check(archive.read(name) == data, "Skill differs from portable copy")
    with ZipFile(RELEASE / "Airkeep-Demo.zip") as archive:
        pages = ["Airkeep-Practice.html", "Airkeep-Try.html"]
        check(sorted(archive.namelist()) == pages, "Unexpected demo entries")
        for name in pages:
            demo = read_public(BUILD / "airkeep" / name)
            check(archive.read(name) == demo, f"Demo mismatch for {name}")
            if name == "Airkeep-Practice.html":
                check(demo == read_public(ROOT / "docs/demo.html"), "Website and packaged lesson differ")
            audit_demo(demo)
            check((b'id="agentlesson"' in demo) == (name == pages[0]), "Wrong practice entry point")
    print(f"Airkeep {VERSION} binary, service, setup, portable, skill, demo and {len(names)} SHA-256 entries verified")


if __name__ == "__main__":
    parser = ArgumentParser()
    parser.add_argument("--packages", action="store_true")
    args = parser.parse_args()
    audit_links()
    if args.packages:
        audit_packages()
