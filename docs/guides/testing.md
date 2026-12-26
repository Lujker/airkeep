[WSL Pulse](../../README.md) / [Build](build.md)

# Local preview checks

Run the Windows suite in a standard, interactive Windows account with the [build prerequisites](build.md), Edge, WebView2 Runtime, Node.js and playwright-core. No PowerShell elevation is needed. The runner honors NODE_PATH. To keep test dependencies under the ignored build directory, the tested setup uses the following commands in PowerShell.

```powershell
npm install --prefix build/ui-deps --no-save --ignore-scripts playwright-core@1.66.0
.\tools\qa.ps1
```

The runner invokes `build.cmd qa`. Use `.\tools\qa.ps1 -Built` after a successful QA build to rerun checks without compiling. Run it from a single checkout at a time. If you change the embedded UI, rebuild before using the packaged test. None of the following fixtures installs the monitor, registers a service, changes the live Pulse profile or stops a distribution.

| Test | Scope |
| --- | --- |
| `widget.exe --packaged-test` | Compares all application resources in the monitor and test binary. Loads the real embedded interface in a hidden WebView2 with an inert command queue. |
| `widget.exe --hover-test` | Uses the real WebView2 flyout outside the virtual desktop. Repeat 100 non-activating visits, vary five scale inputs, replace the synthetic anchor five times and simulate redaction and lock. There is no real Explorer restart, physical monitor change or system lock. |
| `widget.exe --idle-test` | Five accelerated release and resume cycles in the hidden Overview fixture. Compare low-memory, suspension (if available) and full teardown using process IDs from the test WebView2 environment. Check that late votes cannot release the controller. |
| `widget.exe --peek-test` | Tests the packaged taskbar notification view, hover privacy, shared state and keyboard controls. |
| `widget.exe --recovery-test` | Exercises the packaged dashboard with a simulated process failure, a real WebView2 recreation, an unanswered approval and a retry limit. No process is forcibly terminated. |
| `shell.js` | Tests keyboard and mouse navigation, layout, both languages, 100–200% scale, restoring positions and cancellation during transfers. |
| `inbox.js`, `peek.js`, `letterbox.js` | Local grouping, privacy, restart, separate agent permissions, stale question revisions, isolation between two senders, revocation and expiry. |
| `inbox-load.js` | Open and expand a mixed 240-entry feed in Edge. Set PULSE_PRIOR_INBOX to a previous trusted local inbox.js for three paired runs. |
| `catalog.js` | Check source progress and status, duplicate handling, live and view-only entries and disabled sources. No downloads or installations. |
| `monitor.js`, `processes.js`, `chronicle.js` | Load cadence, terminal continuity, process inspector and 6,000-row virtualization, history and gaps. |
| `widget.exe --migration-test` | Uses a volatile registry branch. Checks legacy rules, holds, revisions, permission preferences, local review, catalog errors and a read-only numeric MCP snapshot in a second isolated process. [Backup recovery](recovery.md) includes ten exits during profile imports, two fresh readers for each checkpoint and a conflicting edit. Service settings are synthetic. The running Windows service is untouched. |
| `widget.exe --efficiency-test` | Compares the self-sampler with PSAPI, simulates PID reuse, verifies bounded caches, fallback RSS parsing, service changes and incremental icon and disk updates. |
| `diagnostics.js` | Compares 40 forecasts with the native engine, checks temporary settings, missing readings, alert controls, keyboard navigation and the four history metrics at multiple scales. |
| `efficiency.js`, `heap.js` | Replay synthetic process and service lists in Edge. Check navigation, incremental updates and full recovery after a mismatch. Report JSON size, layout time and garbage-collected JS heap plus backing stores. Only check structural properties and release of old data. Timings depend on the machine. |
| `widget.exe --stop-test` | Uses synthetic process trees and the test program's own short-lived child processes. |
| `ui-test.exe` | Invokes UI Automation on a separate fixture process. Checks buttons, passwords, ambiguous controls, a focus change and a simulated lock signal. The indicator stays hidden. |
| `dashboard.js`, `board.js`, `studio.js`, `systems.js`, `workspace.js`, `stop.js` | Use isolated browser pages for existing user interface behavior. Archived renderer fixtures only run in tests. |
| `automation.js`, `compatibility.js`, `parity.js` | Cover the current editor in both languages and two scale factors, legacy data, large boards, nested edits, connection forms, recording import, visible changes and UI/MCP forecasts. |
| `agent.js` | Exercises local JSON-RPC over stdio with a fresh test registry. The examples in the access guide use placeholders for live revisions. |
| `transport.js` | Uses an ephemeral loopback server and dummy credentials. Counts requests, checks disabled targets, cancellation, limits, retries, JSON, redirects and duplicate suppression. |
| `interactive.js` | Uses private WebView2 sessions and a loopback-only fixture. Verifies dynamic content, synthetic sign-in, a generated file, cancellation, origin checks, cold starts and disposal of temporary profiles. |

The browser fixtures can leave WebView2 runtime caches under `build/fixtures`. They do not use the installed application's browser profile. These checks do not prove delivery to an external provider, compatibility with a specific site, UAC prompts or a genuine Windows reboot.

On Linux use the same source revision and temporary filesystem fixtures.

```sh
python3 -I tests/linux_hooks.py
python3 -I tests/linux_storage.py
python3 -I tests/linux_inspect.py
python3 -I tests/linux_summary.py
```

Run `node tests/turnover.js` separately for a longer process-list test. It changes 24 process identities and icon paths on every simulated second with 400 rows. Across 1,280 updates and 16 tab switches, it checks that the event log and samples stay bounded and that leaving Resources releases process rows, icons and per-process charts. It reports JS memory after each return without writing a heap dump.

To compare two local dashboard files, run `node tests/heap.js <older-dashboard.html>`. The reference receives the complete icon set and configuration, while the new dashboard receives incremental frames. The fixture replays 400 processes with 160 icons, then 400 services with two changed records per refresh. Use the same computer, browser and viewport. This measures the test renderer's JavaScript allocation. It cannot establish total PC memory savings.

For a paired UI benchmark, run the following in an ordinary Windows account after `build.cmd qa`. The reference step needs the two local revisions described in the cross-version test below. It links the exact same optimized test object against the earlier dashboard and studio. Both fixtures load the same terminal stylesheet and skip terminal initialization.

```bat
tests\upgrade.cmd reference
python tests/pace.py build/pace-reference.exe build/widget.exe --out build/comparison.jsonl
```

Choose a new output file per build. The script resumes missing samples only with the same two binary hashes and timing protocol. Protocol 2 uses a numbered reply after a synchronous layout read in the dashboard. This measures the host, delivery, script, layout and reply. GPU presentation is outside this measurement. Do not compare the absolute times with earlier polling runs. The test alternates five reference and candidate runs per mode with 400 synthetic processes, a visible controller in an offscreen parent for 20 seconds, then six seconds hidden and a return. It measures the test host and associated WebView2 processes. Summed working sets may double count shared pages. A GPU, service, live guest and other workloads can affect these results. Use `--summarize` to read existing measurements without opening a WebView.

For an optional local benchmark, `build\widget.exe --bench-guest <distribution>` reads aggregate timings and payload sizes in five pairs. Use a disposable running guest with no manual hold. It never requests a start or release of a hold. The default suite uses synthetic Linux readings.

Use [Build and test](build.md) to create the installer and portable ZIP. The hosted runner's install and uninstall test belongs on a disposable Windows machine. Keep it separate from a user's installed copy.

### Windows message and output handling

In a normal session after the QA build run `build\pipes.exe --measure` for transfer timings at 8 KiB, 256 KiB and 1 MiB. It starts only the disposable test program. The standard QA run checks cancellation, an unavailable guest, split Unicode, timeouts, byte limits and isolation of inherited handles. It does not register a WSL distribution.

`build\widget.exe --frame-test` replays process snapshots to a hidden test WebView. It compares constructing the message on the UI thread and preparing it on the existing worker. Each BRIDGE line reports times in milliseconds for serialization on the worker, submission on the UI thread and the interval from returning from submission to receiving the matching layout reply. Compare these costs separately. Moving work off the UI thread does not guarantee a shorter end-to-end delay.

### Rendering costs and retained state

`node tests/dashboard-frames.js` runs five process-list workloads in a local browser on synthetic data. Optionally point `PULSE_FRAME_BASE` at a trusted source snapshot containing dashboard.html and studio.js. The harness then alternates old and new pages in each language over three rounds. See build/frames-measured.json for per-frame JavaScript and layout costs. `--profile --quick` instruments the rendering stages separately. Those measurements include the cost of the probes.

`node tests/turnover.js` cycles through 1,280 incoming frames and 16 visits. Alternate visits use the parent tree. The assertions cover bounded event retention and the release of process records, hierarchy links, metadata and icons. These page tests complement the native timing replay.

## Cross-version profile rehearsal

After `build.cmd qa`, use `tests\upgrade.cmd` from an ordinary user session with Node, Edge, Playwright and local git history. This optional fixture needs the stable 1.12.4 revision and the private 1.13.1 preview baseline named in `tests/upgrade.js`. It reads only pinned sources from the local git database. It never fetches a missing revision.

The fixture builds three isolated readers and opens each dashboard over an inert bridge. It creates Windows and WSL startup data in a volatile test hive, renders the old board, moves a node, loads the resulting settings in the candidate and changes compact mode. The check compares every captured value before and after saving, then opens the profile again with the previous reader. `build/upgrade/result.json` contains counts, version numbers and test results. It contains no live profile data.

The service test uses synthetic ownership and compatibility flags. It checks whether the monitor would accept the binding and never installs a service. Updating a real service still requires explicit local approval. These tests do not validate installing, uninstalling or downgrading the application on the host.

## Desktop lab

Run `node tools/desktop-lab.js` to build both [offline demos](desktop-lab.md). In a regular PowerShell terminal with the UI prerequisites, use `.\tools\qa-desktop.ps1 -Measure`. It includes the isolated MCP exchange with `build/widget.exe`. To test the page without a Windows build, add `-BrowserOnly`. Screenshots use fixtures only. The tests use no Windows shell replacement, AppBar, startup entry, elevated helper or real desktop automation.

The matrix records **simulated** viewports and scale factors. An interactive check also exercises a live change of devicePixelRatio in Edge while entering a reply. Geometry, hot unplug, loss of a simulated shell, a deliberately delayed response and a disposable worker exit test the fallback model. They do not verify a real Explorer restart or an installed companion.

For an extended offline run, use `node tests/desktop-cost.js --long` (two runs of 1,000 openings per layout) or `--soak` (one run of 5,000 per layout). Each records ten post-collection samples of JavaScript memory and backing storage, checks the closed DOM count and measures the time through layout. This timing excludes GPU presentation. The default `tools/qa.ps1` also runs `tests/site.js` to validate the local site at six widths in both languages.

For separate Windows process measurements, open a Visual Studio x64 developer prompt at the repo root.

```bat
cl /nologo /std:c++20 /O2 /EHsc /DNOMINMAX tests\lab-meter.cpp /Fo:build\lab-meter.obj /Fe:build\lab-meter.exe
node tests\desktop-pairs.js
```

The optional `--paired` argument compares five alternating launches each of the current demo and an earlier local copy of its self-contained Russian page saved as `build/bench145/baseline.html`. Use a trusted, locally generated baseline. The report in `build/desktop-lab/Edge-pairs.json` includes the startup interval, idle, repeated openings, search, a second independent browser page and return to one page. It covers the test Edge process group. It cannot establish the cost of a native taskbar companion. The meter omits unavailable GPU data and incomplete memory counts. CPU intervals with a changed process set are excluded. Compare runs on the same host under similar load.
