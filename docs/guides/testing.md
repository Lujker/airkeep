[Airkeep](../../README.md) / [Build](build.md)

# Local preview checks

Run the Windows suite in a standard, interactive Windows account with the [build prerequisites](build.md), Edge, WebView2 Runtime, Node.js and playwright-core. No PowerShell elevation is needed. The runner honors NODE_PATH. To keep test dependencies under the ignored build directory, the tested setup uses the following commands in PowerShell.

```powershell
npm install --prefix build/ui-deps --no-save --ignore-scripts playwright-core@1.66.0
.\tools\qa.ps1
```

The runner invokes `build.cmd qa`. Use `.\tools\qa.ps1 -Built` after a successful QA build to rerun checks without compiling. Run it from a single checkout at a time. If you change the embedded UI, rebuild before using the packaged test. None of the following fixtures installs the monitor, registers a service, changes the live monitor profile or stops a distribution.

| Test | Scope |
| --- | --- |
| `widget.exe --packaged-test` | Compares all application resources in the monitor and test binary. Loads the real embedded interface in a hidden WebView2 with an inert command queue. The main navigation carries a minimal shell. The host checks its navigation ID, delivers the local styles and startup scripts once and releases their buffer. The fixture checks startup size and exports, first render, deferred board loading and terminal loading. |
| `widget.exe --hover-test` | Uses the real WebView2 flyout outside the virtual desktop. Repeat 100 non-activating visits, vary five scale inputs, replace the synthetic anchor five times and simulate redaction and lock. There is no real Explorer restart, physical monitor change or system lock. |
| `node tests/air-residency.js` | Optional isolated measurements on Windows. The native host, main WebView, site workflow WebView and 100 UI Automation reads use separate counters. The visible tool window is an inert local test. Add `--pairs <reference-build-root>` for five alternating pairs with matching test harnesses. Use `--sessions` for 100 loopback sessions with cancellation, ambiguous elements and timeouts. The fixture lets the browser retire profiles on exit and, if necessary, the next cold start. No user-data folder is removed by the test. |
| `widget.exe --air-cycle-test` | Warm up 10 times, then handle 100 show and hide notifications. Verify fresh 400-row packets on return, page visits, errors, USER and GDI object counts, process handles and DOM size. The parent stays offscreen. |
| `air-access.js` | Request control names from the Edge accessibility tree and test user-defined names that also happen to be UI labels. |
| `air-entry.js`, `air-travel.js` | Open the board for the first time, change destinations mid-load, simulate failure and retry. Check the selected rail button after nine resizes and keyboard reorders. Interrupt navigation and check the cursor position at reversal. Reorder cards with the keyboard and check focus and motion during 40 samples, with reduced motion and forced colors. Pause and resume a board rehearsal at a breakpoint, in the background and on a tab change. Check that the progress indicator uses the simulated step count and the clock stops while paused. |
| `air-wire.cpp`, `air-traces.js`, `air-retained.js` | Compare the numeric stream with ordinary JSON and track 61 samples across process births, gaps and changes in list size. Measure retained JavaScript memory and array backing storage on 400 and 6,000 synthetic rows. To compare with the previous version, give `node tests/air-retained.js` the path to a verified local copy of its `src` directory. |
| `air-first-frame.js` | Optional. Pass the trusted preview.8 `src` directory as the first argument. Compare five first navigation paths with four alternating pairs each. Each visit uses a fresh offline browser at 1080 × 850, waits for content paint and measures the time to settle plus the longest gap between rendering callbacks. `build/airkeep/first-navigation.json` reports the lower median of each version and the number of faster pairs. |
| `air-motion.js` | Check the 110, 160 and 200 ms effects on the browser timeline, a single hover or keyboard example, no continuous idle examples, and Windows and app motion limits. Time the active button and the last accompanying animation separately. Intervals between browser rendering callbacks help detect stalls. They do not measure display refresh rate. Add `--measure` for four Edge launches and eight first visits, followed by 32 repeat visits. Repeat with `--after-paint` to dispatch after [first contentful paint](https://developer.mozilla.org/en-US/docs/Web/API/PerformancePaintTiming) and two animation callbacks. Keep the two JSON files separate. Neither run measures physical display time. |
| `air-home.js`, `air-theme.js`, `air-processes.js`, `air-time.js` | Clock corrections, stale inventory, theme changes, keyboard use, virtualized scroll, process identity, packed frames and event lookup around a chart point. |
| `air-close.js`, `air-start.js`, `air-disks.js` | Drafts and close requests, startup conflicts, disk review, cancel state and space receipts in both languages. `--migration-test` uses a fake WSL backend and a real Windows TAR reader on a disposable archive. |
| `air-native.cmd` | Disposable filesystem, link swaps, exclusions and cancellation. Fixtures for startup rollback and process priority recovery use only test data and child processes. |
| `air-clean.js`, `air-housekeeping.js`, `air-demo.js`, `air-guides.js`, `air-watch.js` | Five category opt-ins, NTFS operation review, duplicate choices, results, free-space warning, inactive draft and interactive demonstration. |
| `air-start.js`, `air-bindings.js` | Conflicting startup mechanisms, migration, suspended bindings and recovery. |
| `air-inbox.js`, `air-islands.js`, `air-lifecycle.js` | Two isolated MCP clients, redaction, three optional groups, all 144 combinations of app stubs, order, size, language and theme, keyboard preview buttons and offscreen process exit. No real shell restart. |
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
| `agent.js` | Exercises local JSON-RPC over stdio with a fresh test registry. Check MCP discovery, opt-in action tags, per-action restrictions, redaction, stale revisions, ordered proposals, revocation and isolation of the mail endpoint. Documentation examples use placeholders for live revisions. |
| `transport.js` | Uses an ephemeral loopback server and dummy credentials. Counts requests, checks disabled targets, cancellation, limits, retries, JSON, redirects and duplicate suppression. |
| `air-site.js`, `air-director.js` | Select controls on local HTML and in the dashboard. Cover ordering, scrolling, sensitivity, idempotent writes, ambiguous matches, cancellation, focus, manual drafts, typed outputs, scope and both offline practice examples, including early cancellation, repeated steps, changing fields and reading an unchecked box as zero. |
| `tests/air-guide.cpp` via `interactive.js` | Run two real WebView2 controls in an isolated test host. Choose an element with the input shield present, reject a protected field, verify the non-mutating check, encrypt a temporary connection, create a disabled draft and replay it against loopback. |
| `interactive.js` | Uses private WebView2 sessions and a loopback-only fixture. Verifies dynamic content, synthetic sign-in, a generated file, cancellation, origin checks, cold starts and disposal of temporary profiles. |

The browser fixtures can leave WebView2 runtime caches under `build/fixtures`. They do not use the installed application's browser profile. These checks do not prove delivery to an external provider, compatibility with a specific site, UAC prompts or a genuine Windows reboot.

On Linux use the same source revision and temporary filesystem fixtures.

```sh
python3 -I tests/linux_hooks.py
python3 -I tests/linux_storage.py
python3 -I tests/linux_inspect.py
python3 -I tests/linux_summary.py
```

On a locked workstation, the normal runner requires a physical hit test that Windows cannot provide. Run `.\tools\qa.ps1 -Built -AllowLockedFixture` to finish the isolated checks. It reports **PENDING** when the input desktop is unavailable, verifies UI Automation control identity and bounds by the test window handle and rejects the password field. The production lock and foreground checks are unchanged. Repeat the regular command on an unlocked desktop for the missing physical point check.

The optional comparison in [Host comparison](airkeep-compatibility.md#host-comparison) uses a shared, offscreen test process and two pinned sets of resources. Run these commands from the root after the QA build, with a compatible x64 MSVC Rust compiler in `RUSTC`. Choose an unused output name after either test binary changes. Each file can resume an interrupted run using the same pair of binaries.

```powershell
tests\air-cost.cmd
python tests/air-cost.py candidate --out build/airkeep/scroll.jsonl
python tests/air-cost.py candidate --steady --out build/airkeep/steady.jsonl
python tests/air-cost.py rust --out build/airkeep/ranking.jsonl
```

The default trace scrolls after every update with 110 ms between iterations. The steady trace delivers the same 12 updates at two-second intervals with no scroll or injected user input. Each pair must yield the same sequence checksum. CPU and peak engine load refer to processes under test. The summed working set can count shared pages more than once. Private committed bytes include nonresident pages. Do not interpret either number as physical memory released. Keep other benchmark jobs idle during each comparison.

For a direct Airkeep-to-Airkeep comparison, retain the trusted **test host** built from the 1.14.0-preview.1 source as `build/airkeep/series/preview1.exe`. Its SHA-256 is recorded under `pairedTrials.candidate.sha256.candidate` in the earlier evaluation kit. Use a digest verified when the control was built. The application executable and the installer are unsuitable for this role. The following commands build only the new C++ test host. Both ends use their own compact encoder and renderer. No Rust toolchain or old Git revisions are needed for this path.

```powershell
$controlHash = (Get-Content build/1.14.0-preview.1/Measurements.json -Raw | ConvertFrom-Json).pairedTrials.candidate.sha256.candidate
tests\air-cost.cmd air1
python tests/air-cost.py candidate --air1 $controlHash --out build/airkeep/series/scroll.jsonl
python tests/air-cost.py candidate --air1 $controlHash --steady --out build/airkeep/series/watch.jsonl
```

Append `--summarize` to a Python command to inspect a completed run with no host launches. This also validates the executable digests, data format, frame counts and order checksums. Each launch records 12 timed updates. The 14 encoder, byte and ranking samples include the first list and the return from the background.

For a preview.7 to preview.8 comparison, retain the preview.7 benchmark as `build/airkeep/series/preview7.exe`, set `$controlHash` to its recorded SHA-256, then run the following in a regular PowerShell terminal. Use fresh output names for each binary. Remove `--default-window` and choose other output names for the larger parent. Run the tests sequentially without other builds.

```powershell
tests\air-cost.cmd geometry
python -IB tests/air-cost.py candidate --air7 $controlHash --native-meter --default-window --out build/airkeep/series/scroll8.jsonl
python -IB tests/air-cost.py candidate --air7 $controlHash --native-meter --default-window --steady --out build/airkeep/series/watch8.jsonl
```

Compare the four stages through the document listener between versions. For the time to post initial data, use the previous host's `startMs.total` and the candidate's `initPosted`. The new host also waits for the renderer's explicit initial render acknowledgement (`awaitRender`). The new total includes this wait. Neither method measures physical presentation.

For a preview.8 to preview.9 comparison keep the previous benchmark at `build/airkeep/series/preview8.exe`. Use the same geometry build and commands above, replacing `--air7` with `--air8` and using new output filenames and the preview.8 benchmark digest. Run both variants again with different filenames and without `--default-window` for 2080 × 1600. Both of these hosts report `initPosted` and the time to the first render acknowledgement. To check retained script memory run `node tests/air-retained.js --deferred-baseline <path-to-preview-8-src>` with the trusted previous interface files. Both sides then defer loading the board.

The process snapshot is serialized once by the worker. The UI sends only Resources frames through [PostWebMessageAsString](https://learn.microsoft.com/en-us/microsoft-edge/webview2/reference/win32/icorewebview2?view=webview2-1.0.3719.77#postwebmessageasstring). The dashboard drops text when that view is inactive. It checks the metrics envelope after parsing and ignores a text message that also carries a command. Other host events use the existing object path. Run `node tests/air-processes.js` to check both forms in English and Russian, including Unicode process names, empty and failed snapshots, stale frames and incorrect page IDs.

After `build.cmd qa`, run `build\widget.exe --frame-test` to compare prepared text against inline object delivery with synthetic Windows process lists. This check mixes encoding, preparation and transfer changes. The independent WebView2 comparison above is the version-to-version measurement.

For a viewport comparison within the current build, use the same test binary for both sizes. This path is independent of the retained control. If you have already run `tests\air-cost.cmd air1`, reuse the resulting binary and skip the compile command. Rebuilding changes its digest.

```powershell
tests\air-cost.cmd geometry
python tests/air-cost.py geometry --out build/airkeep/series/sizes.jsonl
python tests/air-cost.py geometry --steady --out build/airkeep/series/sizes-steady.jsonl
```

The `stress` parent is 2080 × 1600. The `default` parent is 1080 × 850, corresponding to the initial desktop window at 100% scale before workspace limits and the resize border. Both use a hidden parent with the WebView2 controller visible for the active samples. The clock starts on entry to the test function. `startMs` separates environment creation, controller creation, synchronous attach, document delivery through the page's ready message and final fixture checks. These timings exclude sign-in and live Windows or Linux collectors. Compare like sizes across releases.

For native GPU metering, add `--native-meter` to each geometry command and use new output names. This measures the test group with the same direct Windows GPU counter as the lightweight collector. It requires the GPU Engine provider. A missing provider aborts that experiment. The ordinary geometry path still uses PDH. Cross-version runs always use the same PDH instrumentation on each side.

#### Windows counter checks

`tests\air-native.cmd` includes synthetic tests for malformed or truncated data, unavailable providers, stale process instances, changing buffer sizes, clock adjustments and counter resets. After that build, the following optional commands run independent, read-only local samples. Each process exits on completion. They never install a service, change permissions or start a distribution.

```powershell
.\build\airkeep\counter-test.exe --probe
.\build\airkeep\counter-test.exe --probe-legacy
.\build\airkeep\counter-test.exe --probe-extended
.\build\airkeep\counter-test.exe --compare
```

The first three paths measure the private commit change relative to a new process. They cover normal collection, the full Windows catalog and escalation to detailed metrics. A true `catalog` field means the full path was requested, including fallback on a machine without suitable counters. For a comparison, use five fresh runs per path in rotating order. Do not subtract these values from total working set or infer a combined saving for an installed service and monitor.

The last command takes 35 successive pairs from [Windows PerfLib](https://learn.microsoft.com/en-us/windows/win32/perfctrs/using-the-perflib-functions-to-consume-counter-data) and PDH. Compare peak and common engine counts. The calls are consecutive and the underlying workload can change between them. The output excludes process identifiers and engine names. The production collector uses [the full PDH path](https://learn.microsoft.com/en-us/windows/win32/api/pdh/nf-pdh-pdhaddenglishcounterw) if the direct provider is unavailable.

#### Additional renderer checks

Run `node tests/turnover.js` separately for a longer process-list test. It changes 24 process identities and icon paths on every simulated second with 400 rows. Across 1,280 updates and 16 tab switches, it checks that the event log and samples stay bounded and that leaving Resources releases process rows, icons and per-process charts. It reports JS memory after each return without writing a heap dump.

To compare two local dashboard files, run `node tests/heap.js <older-dashboard.html>`. The reference receives the complete icon set and configuration, while the new dashboard receives incremental frames. The fixture replays 400 processes with 160 icons, then 400 services with two changed records per refresh. Use the same computer, browser and viewport. This measures the test renderer's JavaScript allocation. It cannot establish total PC memory savings.

For a paired UI benchmark, run the following in an ordinary Windows account after `build.cmd qa`. The reference step needs the three local revisions described in the cross-version test below. It links the exact same optimized test object against the earlier dashboard and studio. Both fixtures load the same terminal stylesheet and skip terminal initialization.

```bat
tests\upgrade.cmd reference
python tests/pace.py build/pace-reference.exe build/widget.exe --out build/comparison.jsonl
```

Choose a new output file per build. The script resumes missing samples only with the same two binary hashes and timing protocol. Protocol 2 uses a numbered reply after a synchronous layout read in the dashboard. This measures the host, delivery, script, layout and reply. GPU presentation is outside this measurement. Do not compare the absolute times with earlier polling runs. The test alternates five reference and candidate runs per mode with 400 synthetic processes, a visible controller in an offscreen parent for 20 seconds, then six seconds hidden and a return. It measures the test host and associated WebView2 processes. Summed working sets may double count shared pages. A GPU, service, live guest and other workloads can affect these results. Use `--summarize` to read existing measurements without opening a WebView.

For an optional local benchmark, `build\widget.exe --bench-guest <distribution>` reads aggregate timings and payload sizes in five pairs. Use a disposable running guest with no manual hold. It never requests a start or release of a hold. The default suite uses synthetic Linux readings.

The existing build workflow also runs the offline component policy cases on Linux and the native test fixtures on Windows. The priority recovery case requires an ordinary user and explicitly skips an elevated runner. Keep a regular-user QA run for that check.

Use [Build and test](build.md) to create the installer and portable ZIP. The hosted runner's install and uninstall test belongs on a disposable Windows machine. Keep it separate from a user's installed copy.

### Windows message and output handling

In a normal session after the QA build run `build\pipes.exe --measure` for transfer timings at 8 KiB, 256 KiB and 1 MiB. It starts only the disposable test program. The standard QA run checks cancellation, an unavailable guest, split Unicode, timeouts, byte limits and isolation of inherited handles. It does not register a WSL distribution.

`build\widget.exe --frame-test` replays process snapshots to a hidden test WebView. It compares constructing the message on the UI thread and preparing it on the existing worker. Each BRIDGE line reports times in milliseconds for serialization on the worker, submission on the UI thread and the interval from returning from submission to receiving the matching layout reply. Compare these costs separately. Moving work off the UI thread does not guarantee a shorter end-to-end delay.

### Rendering costs and retained state

`node tests/dashboard-frames.js` runs five process-list workloads in a local browser on synthetic data. Optionally point `PULSE_FRAME_BASE` at a trusted source snapshot containing dashboard.html and studio.js. The harness then alternates old and new pages in each language over three rounds. See build/frames-measured.json for per-frame JavaScript and layout costs. `--profile --quick` instruments the rendering stages separately. Those measurements include the cost of the probes.

`node tests/turnover.js` cycles through 1,280 incoming frames and 16 visits. Alternate visits use the parent tree. The assertions cover bounded event retention and the release of process records, hierarchy links, metadata and icons. These page tests complement the native timing replay.

## Website and Windows actions

After the QA build, `node tests/interactive.js --guide` focuses on the private page selection fixture. Use `node tests/interactive.js` for the whole replay and disposal check. The desktop test uses a separate window owned by the fixture. The physical point test needs an unlocked input desktop. A `PENDING` line from `-AllowLockedFixture` leaves that case open.

For a cross-process Windows trial run `tests\air-app-guide.cmd` from the repository root after `build.cmd qa`. Its separate test host uses the real editor, native control inventory, local vault and action runner against the non-activating `build\ui-test.exe` child only. It simulates focus and a locked state in the test library, keeps the normal dashboard dispatcher disconnected, and redirects preferences to a temporary registry key. Only the read action should be visible in the simulated agent catalog. The trial does not substitute for checking physical input on an unlocked desktop.

Run `node tests/air-practice.js --verify` and `node tests/air-practice-ui.js` in a standard Windows session to test the published lesson. The first command compares the recorded examples with the native MCP fixture. The packaging command uses `--bundle` to rebuild both pages without running MCP on elevated hosts. See [build instructions](build.md) to refresh the recorded data. Open the single file `build/airkeep/Airkeep-Practice.html` on a desktop or phone. It starts in the website exercise. The Lesson button compares six requests using recorded results from `widget.exe --test-actions`, including a Windows-to-site workflow, a repeated edit and two refusals. The examples export only invented aliases and selected response fields. The page has no MCP transport, executable commands or external assets. The tests cover keyboard, touch emulation, both themes, both languages, narrow screens and returning to the editor.

Run `node tests/air-director.js cycles` for a repeat test. After warming up a single loaded editor, the test opens and closes it 100 times, alternating website and Windows examples. It includes closing during playback, returning keyboard focus, checking listener and DOM counts after garbage collection, and verifying that no example sends an action to a real target. Times cover scripted work and forced layout in a test renderer. They exclude website loading and native UI Automation.

### Action editor, keys and temporary consent

Build with `build.cmd qa`. The shipped editor is packed separately. The packer and `widget.exe --packaged-test` both check byte equality after decoding. The host checks the packed and decoded budgets as well as cold and board entry sizes. For faster iteration after editing the director source, repeat the packing and resource steps before testing a native host.

- Run `node tests/air-director.js timeline actionCards clientKeys discovery` with the isolated renderer. Cover playback, editing a specific step, narrow screens, nested groups, agent settings, selection, cancellation, plan review and importing.
- Run `build\widget.exe --test-personal` for grants, revocation, key rotation, draft validation, stale permissions and the legacy endpoint. Use `node tests/air-study.js` for temporary discovery through separate stdio child processes. It exercises races, disallowed operations, stale IDs, expiry and scope changes with generated credentials and a synthetic inventory.
- Run `node tests/air-study-time.js` on a machine that will stay awake for just over a minute. It checks a stalled editor, polls until real consent expires, rejects late submissions and cancels a maximum-length plan before import. It uses isolated test endpoints and does not change power settings.
- The private WebView2 guide and `tests\air-app-guide.cmd` exercise the consent round trip with real controls in a loopback page and a dedicated Windows fixture. Test-only approval does not grant anything in the user profile. The optional physical point test remains separate.
- Rebuild `node tests/air-sandbox.js` and check `node tests/air-sandbox-ui.js` for the two offline routes ending in `/actions/inspect` and `/actions/inspectapp`. Both start with an empty selection. Only a sample response is available there.

## Cross-version profile rehearsal

After `build.cmd qa`, use `tests\upgrade.cmd` from an ordinary user session with Node, Edge, Playwright and local git history. This optional fixture needs the stable 1.12.4 revision, the first 1.13.1 preview and the 1.13.9-preview.2 revision pinned in `tests/upgrade.js`. It reads only pinned sources from the local git database. It never fetches a missing revision.

To add a retained 1.14.0-preview.1 control after the regular matrix passes, use `node tests/upgrade.js --air1` with that version's trusted upgrade **test fixture** in `build/upgrade/air1.exe` and the matching dashboard, studio, inbox and lookup sources in `build/upgrade/air1/`. The optional check reads back the sealed historical samples and both inboxes as well as running the bilingual profile test. Never substitute the installed application for a fixture.
The previous preview can be checked in the same pass with `node tests/upgrade.js --air1 --air7`. Preserve preview.7's verified `build/upgrade/next.exe` as `air7.exe` in that directory before compiling the new fixture and put the corresponding four trusted interface files under `build/upgrade/air7/`. With both controls this gives ten profile transfers and three history replays.

For preview.9, also retain preview.8's verified test executable as `build/upgrade/air8.exe` and the matching four interface files in `build/upgrade/air8/`. Run `node tests/upgrade.js --air1 --air7 --air8` for twelve transfers. The installer, service and user profile are outside this test.


For preview.10, preserve the preview.9 test executable as `build/upgrade/air9.exe` and its four matching files under `build/upgrade/air9/`. Use `node tests/upgrade.js --air1 --air7 --air8 --air9` for fourteen transfers. Only use matching trusted fixture binaries. No real credentials are transferred.

To include preview.10, retain its verified upgrade test executable as `build/upgrade/air10.exe` and the matching `dashboard.html`, `studio.js`, `inbox.js` and `lookup.js` in `build/upgrade/air10/`. Then run `node tests/upgrade.js --air1 --air7 --air8 --air9 --air10`.

For the 1.14.0 release, retain the preview.11 test fixture as `build/upgrade/air11.exe` and the four corresponding UI sources in `build/upgrade/air11/`. Include `--air11` alongside the switches for the retained versions. Only the upgrade fixture accepts this synthetic profile. Never use an installed monitor for these checks.

For 1.14.0 the Windows suite includes `tests/air-tabs.cmd` (a separate WPF fixture with simulated focus), `node tests/air-journey.js` (two isolated MCP navigation clients and a read-only one), and `node tests/air-skill.js` (the 11 actual examples bundled in the skill). The site fixture also explores an off-screen link, fills in a local period, refreshes once and waits for a changing total. `node tests/interactive.js --guide` runs just the picker and connected editor cases. `tests/air-app-guide.cmd` adds the packaged Windows editor with a separate fixture process. All test targets are synthetic. A physical desktop check and a real owner-approved client are separate acceptance steps.

The fixture builds four isolated readers and opens each dashboard over an inert bridge. It creates Windows and WSL startup data in a volatile test hive, renders the old board, moves a node, loads the resulting settings in the candidate and changes compact mode. The check compares every captured value before and after saving, then opens the profile again with the previous reader. The incoming executable also rehearses the optional Setup copy without launching the installer. A separate process opens each of the six encrypted files (eight when the retained Airkeep fixture is included) and verifies the restore preview for two synthetic registrations. The test rejects interrupted restores, malformed values, embedded NULs, a concurrent change, temporary destinations, existing files and cancelled selection. `build/upgrade/result.json` contains counts, version numbers and test results. It contains no live profile data.

The two recent readers additionally round-trip protected inbox files, 180 historical samples, a service event and permissions. The service test uses synthetic ownership and compatibility flags. It checks whether the monitor would accept the binding and never installs a service. Updating a real service still requires explicit local approval. These tests do not validate installing, uninstalling or downgrading the application on the host.

## Preview preflight

Run `python -IB tests/air-release.py` with Python 3.10 or later to check local link targets, version references and the gallery. After packaging, add `--packages` to compare the tested binary to the only ZIP entry and the tested helper to the embedded bytes. The test checks version, brand, four digests, the two aliases, and local path markers. It does not run the installer. Desktop installation is a separate test on a clean machine.

`node tests/air-pages.js` renders eight synthetic screens in both languages and themes to `build/site-assets`. It also captures the event viewer, file tree, quick bar and memory settings in English light and Russian dark using the native QA renderer for taskbar tiles. Use `--guides` to capture only these eight extra screens. Add `--accessibility` to check accessible control names, including shadow content. Add `--contrast` for a separate text pass against sampled rendered backgrounds. Inspect the report in `build/site-assets/contrast.json`. It covers the sampled gallery and does not certify all UI states or native surfaces. Review all 40 before copying them into `docs`. `node tools/airkeep-tour.js` builds a standalone local tour from the 32 main images. `node tests/site.js --portable` checks that file. `node tests/air-demo.js` builds a separate desktop walkthrough that cannot delete real files.

For an interactive sample of the actual renderer, run `node tests/air-sandbox.js` after the QA build. It embeds the synthetic fixtures, local view scripts and reusable taskbar group images from the native test renderer in `build/airkeep/Airkeep-Try.html`. The app runs in a scripts-only sandbox with a simulated host. It cannot reach the dashboard bridge. No local profile, inbox messages or telemetry are needed. Run `node tests/air-sandbox-ui.js` to exercise 18 routes, practice actions, the native forecast replay, both themes, reset, scan cancellation, exclusions, local edits, rollback, replies and keyboard reordering. The preview should show the same number of pending questions and unread messages as the inbox, including after a reply and Mark all read. Both sandbox steps are also part of the full QA suite. The test checks the sandbox restrictions and rejects external requests, dialogs and downloads.

Run `node tests/air-touch.js` against the generated file to check touch input and portrait to landscape changes with an unsent reply and a checked set of example actions. The test uses three emulated Chromium viewports. It does not cover phone file handlers, soft keyboards or physical displays.

An optional longer `build\widget.exe --air-soak-test` run takes 1,000 show/hide cycles after warm-up. It visits Overview, Environments and Resources on every cycle, verifies fresh rows and checks handles, GDI, USER and DOM counts. It reports private commits separately for the app and for WebView2 after the same three-second hidden interval every 100 cycles. This is a cache and retention check. Runtime-dependent cache sizes are observations, without a fixed memory threshold.

For comparative CPU, memory, GPU, startup and layout timings, see [the comparison setup and boundaries](airkeep-compatibility.md#host-comparison). Run the pairs without other compilers and tests competing for resources.

## Desktop lab

Run `node tools/desktop-lab.js` to build both [offline demos](desktop-lab.md). In a regular PowerShell terminal with the UI prerequisites, use `.\tools\qa-desktop.ps1 -Measure`. It includes the isolated MCP exchange with `build/widget.exe`. To test the page without a Windows build, add `-BrowserOnly`. Screenshots use fixtures only. The tests use no Windows shell replacement, AppBar, startup entry, elevated helper or real desktop automation.

The center-tile test uses the same rendered-text contrast probe as the dashboard gallery. It samples the home view, a question with a reply field and the activity feed in both themes. It also checks keyboard and wheel navigation, preservation of independent drafts, privacy and interruption by a higher-priority item.

The matrix records **simulated** viewports and scale factors. An interactive check also exercises a live change of devicePixelRatio in Edge while entering a reply. Geometry, hot unplug, loss of a simulated shell, a deliberately delayed response and a disposable worker exit test the fallback model. They do not verify a real Explorer restart or an installed companion.

For an extended offline run, use `node tests/desktop-cost.js --long` (two runs of 1,000 openings per layout) or `--soak` (one run of 5,000 per layout). Each records ten post-collection samples of JavaScript memory and backing storage, checks the closed DOM count and measures the time through layout. This timing excludes GPU presentation. The default `tools/qa.ps1` also runs `tests/site.js` to validate the local site at six widths in both languages.

For separate Windows process measurements, open a Visual Studio x64 developer prompt at the repo root.

```bat
cl /nologo /std:c++20 /O2 /EHsc /DNOMINMAX tests\lab-meter.cpp /Fo:build\lab-meter.obj /Fe:build\lab-meter.exe
node tests\desktop-pairs.js
```

The optional `--paired` argument compares five alternating launches each of the current demo and an earlier local copy of its self-contained Russian page saved as `build/bench145/baseline.html`. Use a trusted, locally generated baseline. The report in `build/desktop-lab/Edge-pairs.json` includes the startup interval, idle, repeated openings, search, a second independent browser page and return to one page. It covers the test Edge process group. It cannot establish the cost of a native taskbar companion. The meter omits unavailable GPU data and incomplete memory counts. CPU intervals with a changed process set are excluded. Compare runs on the same host under similar load.
