[Airkeep](../../README.md)

# Build and test

Use an x64 Windows machine, Visual Studio 2022 or newer with Desktop development with C++, and a recent Windows SDK. Run from the repository root in Command Prompt.

```bat
build.cmd qa
```

The build compiles `tools/pack-editor.cpp` and uses the Windows Compression API to pack the editor before compiling resources. No separate compressor is required. The packer checks that the result decodes to the exact local source.

The application keeps the executable name `WslPulse.exe` for compatibility. Launching it with `--host` uses the current Windows account and can run saved actions. Use fixtures for testing or a disposable account for an actual installation.

The build runs the core and off-screen widget tests. Use [the full local regression suite](testing.md) to check the packaged WebView2 interface, automation engine, Windows controls, local HTTP and MCP. For additional checks in a non-elevated session, run the following after building. The dashboard test uses Edge with playwright-core available to Node. The migration and MCP fixtures redirect registry writes to a temporary test key.

```bat
build\widget.exe --migration-test
node tests/agent.js
node tests/dashboard.js
node tests/workspace.js
node tests/board.js
node tests/systems.js
node tests/studio.js
node tests/stop.js
build\widget.exe --stop-test
py -3 tests/linux_hooks.py
```

`build.cmd live` additionally checks live counters and WSL on a machine with WSL installed. It prints aggregate readings only.

To package locally, run `.\tools\package.ps1 -Compiler 'path\to\ISCC.exe'` in PowerShell with Inno Setup 7. Alternatively, `-FetchCompiler` verifies and unpacks a pinned compiler into the ignored build folder. The installer and portable ZIP use the Airkeep brand. The older asset names are byte-identical copies for the stable client. Packaging rebuilds the two example pages from the reviewed sample data in `docs/demo.html` without opening an MCP endpoint. The standalone skill ZIP contains the same three files as the installed copy. The demo ZIP holds two offline HTML pages with sample data. Keep all six SHA-256 entries together when checking a full release directory. Packages appear under `build\release`.

To refresh the browser demo, run `node tests/air-sandbox.js` and `node tests/air-practice.js` in a standard Windows session after building. Review `build/airkeep/Airkeep-Practice.html`, copy it to `docs/demo.html` and run `node tests/air-practice.js --verify`. This checks the six recorded examples against the isolated MCP fixture. Run `python -IB tests/air-release.py --packages` and `node tests/site.js` before publishing. The sandboxed page and packaged lesson must match byte for byte. The UI tests cover direct links on desktop and phone layouts and reject external requests.

The [Windows workflow](../../.github/workflows/windows.yml) builds, tests, installs, compares hashes and uninstalls on a hosted Windows runner. A matching version tag publishes the packages and checksums to Releases. GitHub Pages serves the static site from `docs/`.

The terminal renderer and fit extension are pinned in [deps.ps1](../../tools/deps.ps1) and embedded with their licenses. Run the filesystem tests on Linux from the repository root. They use temporary directories and mock package cleanup.

```sh
python3 -I tests/linux_storage.py
python3 -I tests/linux_inspect.py
```
