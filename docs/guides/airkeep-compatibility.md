# Upgrading from WSL Pulse to Airkeep

Airkeep 1.14.0 continues the existing update feed and keeps the Windows profile and internal application identifiers. Both packages use the same settings for the current Windows user. Use a disposable account for an isolated trial.

| Surface | 1.12.4 | 1.13.9-preview.2 | Airkeep migration contract |
| --- | --- | --- | --- |
| Overview | Hardware and widgets | More sources and navigation state | Preserve widget order, visibility, sizes and user choices. Do not infer physical adapter counts from labels. |
| Resources | Process groups and events | Incremental icons, grouping, adaptive sampling | Process identity includes start time. A stopped process must never target a reused PID. Preserve pins, sort and speed. |
| WSL and Docker | Files, terminals, services and holds | Configuration changes, workspace and recovery | Preserve holds, unit order, manual overrides and startup delays. Never start a distribution to inspect a setting. |
| Automation | Graph, subgraphs, sequence, legacy rules | Interaction steps and data bindings | Round-trip original graph and rules before editing. A monitor update never reorders actions or enables login. |
| Permissions | Per-user preferences and trusted helper | Same privilege boundary | Preserve requested scopes. An old binary's trust does not authorize a new binary. Rebind explicitly via the Permissions page if needed. |
| History | Resource cache and action logs | Diagnostics and event investigation | Keep collection opt-in and file locations. Avoid writes on read. Existing history is separate from dashboard preferences. |
| Agent access | Local graph tools | Inbox and interactive actions | Keep prior opt-in. Tools never gain wider access from a UI upgrade. |
| Optimization | Recommendations and profiles | Trials, comparisons and recovery | Preserve the stored environment and exclusions. Do not silently switch to a new policy. |

## Temporary navigation and bindings

No stored client gains section navigation on upgrade. Review **Settings → MCP** and authorize discovery separately for each new session. Existing workflows keep prior timing unless the owner configures a condition. New route steps and conditions are available in 1.14.0. Older versions can reject steps or ignore a wait. Disable new workflows and MCP before opening an older build. Recheck the target and timing before resuming.

The installer and portable package include the `skills/airkeep-mcp` folder. Merely installing Airkeep does not register it with a client, issue a key or change a client profile.

## Personal clients

An upgrade keeps existing client settings. Setting up a personal action key is optional. **Personal keys only** enables the scoped action endpoint and closes the general one. **Summary and drafts** can keep the general endpoint available for other work. Issuing the first action key excludes generic callers from websites and Windows targets even if the last key is revoked. The inbox endpoint has independent credentials. [Review the setup](discovery.md).

The new key verifier and grants belong to this Windows account. A temporary list of reviewed control names and an unaccepted plan expire in memory. Do not rely on an older executable to enforce these rules. Switch MCP off in this version before downgrading, disconnect the clients and review the previous version's sharing settings before enabling them again. An older client can also ignore new website delays. Recheck timing before running such a workflow.

## Test route

Use an ordinary Windows account. Build the fixture, run `tests\upgrade.cmd` and inspect the generated report under `build/upgrade`. It uses volatile redirected HKCU and synthetic data, not a local user's configuration. Compare settings after a read and after one intentional desktop preference edit. Opening generated profiles in the original reader checks compatibility of shared keys only. The fixture also copies 180 historical samples, a service event, two protected inbox stores and access flags from the preceding preview. It checks readback twice with the new binary and once again with the old one. The default matrix covers two languages and three prior readers. With the optional retained 1.14.0-preview.1 fixture, eight paths cover four readers. The additional fixture also tests encrypted settings copies and history. A local fixture cannot prove the behaviour of an installed helper or a Windows installer on another computer.

### Settings copy in the upgrade wizard

An optional task for an existing profile runs the incoming executable from the installer’s private temporary directory before replacing files. It holds the single-monitor mutex, requires a regular Windows session and has no path or silent export argument. It uses only supported settings and existing local WSL registration IDs. There is no live inventory command, autostart, restore or service update in this path. A pending restore, mismatched data, failed verification or a cancelled file dialog stops replacement. An existing file is never truncated. The test reopens the encrypted copy in a fresh process, compares both distribution plans and checks the restore preview without applying it. A real setup run requires a disposable Windows account.

## Identity during the transition

| Surface | Visible name or action | What remains compatible |
| --- | --- | --- |
| App, tray, desktop, Start and notification display | Airkeep | Existing registration and notification identity. Only matching shortcuts for the same executable and `--widget` arguments can be retired after their replacement is verified. |
| Windows setup and portable package | `Airkeep-Setup-x64.exe` and `Airkeep-Portable-x64.zip` | Same installer AppId, per-user scope, x64, executable `WslPulse.exe`, single-monitor lock and launch switches. An upgrade reuses its previous directory. A new install defaults to `%LOCALAPPDATA%\Airkeep`. |
| Sign-in | New installations can opt in to `Airkeep.lnk`. | A previous `WSL Pulse.lnk` keeps its exact filename, including Windows startup approval. No recreation based on a remembered installer task. A conflicting pair or unrelated target is left untouched. |
| Privileged operations | Airkeep Service after an explicit service install or refresh | Keep the sole `WslPulsePrivileged` registration, protected directory, client digest validation and scopes. Setup does not grant access. Reconfirm in Permissions when the executable changes. |
| Local state | Appearance, board, manual holds, history, prior bindings and optional panels | Keep the existing per-user registry branch, graph cache, WebView data, private copy format, WSL task identity and startup markers. New optional bar preferences stay on this PC. |
| Automation clients | Existing local connections | MCP commands, stdin/stdout protocol and saved permissions keep their names. The storage watch creates a disabled proposal. A separate profile editor is retired. |
| Updates and published links | Airkeep ships both naming schemes. | Previous clients download `WSL-Pulse-Setup-x64.exe`. The two installer names point to files of the same size and SHA-256. The same applies to the two portable ZIP names. |
| Repository and site | The application, site and guides use Airkeep. | The repository remains `Lujker/wsl-pulse`. Existing links and the update feed still work. |

The setup uses Inno Setup's [previous application directory](https://jrsoftware.org/inno-setup/documentation/topic_setup_usepreviousappdir.htm) and conditionally creates [shortcuts](https://jrsoftware.org/inno-setup/documentation/topic_iconssection.htm). A second copy extracted from a ZIP shares the Windows user's configuration. Running it separately is unsuitable for a clean test.

## Returning to the previous version

1. Keep the exact installer you are using. Before upgrading, make a **Private copy** in **Settings → Backup and transfer** if available in that version. Keep this file local to the same account. A layout JSON contains display preferences only. Take a separate backup of important distributions and user data.
2. Finish edits, close the monitor through its tray menu and use the same installation folder. Leave running distributions alone. Open the dashboard normally. Check your sign-in entry, service scope, stopped distributions and board before applying edits. If the helper shows a different version, review permissions and confirm the explicit service update only for the build you intend to use.
3. For rollback, save new work separately. Version 1.12.4 cannot import a .pulse file. If you need the earlier settings, review the private copy and restore it in Airkeep before reinstalling 1.12.4. Exit the monitor and run the previous installer in the same folder. **Do not uninstall first** if you intend to retain the helper. If an Airkeep sign-in entry already exists, clear the login task in the older installer. Version 1.12.4 uses a different shortcut name and can add a second sign-in entry. Verify sign-in, service trust, startup holds, schedules and the board before enabling any new actions.
4. A prior reader may not understand new nodes such as a disk-space condition. Do not rely on reverse conversion of edits made with a newer version. A settings file cannot restore deleted files, virtual disks, credentials, Windows policy, notification history or machine approval. During an interrupted settings restore, changes made independently take precedence.

## Host comparison

### Airkeep 1.14.0-preview.8 to preview.9

These are local Windows 10 x64 results. The [test procedure](testing.md) covers the isolated hosts and synthetic profiles. The installed monitor and its user data were outside the experiment.

#### Switching tabs

Five first transitions used four alternating pairs each. Every visit started a fresh offline Edge session at 1080 × 850, waited for the first content paint and used the same fixture in both versions. The tall layout no longer clips the rounded navigation twice. Compact layouts keep scrolling and bring the active button into view. Timings run from activating a tab to the rendering callback after the animations settle. Columns use the lower median of each group. The largest callback gap is a measure of renderer stalls. These tests do not establish monitor FPS.

| First transition | Through layout (ms) | Settled (ms) | Largest gap (ms) | Faster to settle |
| --- | ---: | ---: | ---: | ---: |
| Overview → Environments | 22.5 → 21.9 | 365.8 → 180.6 | 323.0 → 71.5 | 4/4 |
| Overview → Resources | 26.5 → 27.7 | 374.9 → 216.4 | 335.1 → 82.0 | 4/4 |
| Settings → Overview | 41.6 → 38.4 | 390.0 → 259.2 | 333.5 → 204.6 | 4/4 |
| Resources → Overview | 27.4 → 29.2 | 266.6 → 232.3 | 148.4 → 152.2 | 4/4 |
| Overview → Settings | 23.4 → 20.4 | 379.5 → 299.2 | 336.6 → 263.7 | 4/4 |
| All 20 pairs | 28.1 → 27.9 | 376.8 → 236.6 | 333.5 → 152.2 | 20/20 |

#### Process list and host memory

The WebView2 comparison used 80 launches with the same process snapshots and native PerfLib meter. Five pairs contributed to each size, window and trace. Observe updates every two seconds. Scroll uses a short burst of updates and scroll events. Timings end at layout. Memory includes the test process and the embedded browser. The wizard loads on demand and stayed closed in these samples. Small or inconsistent changes can reflect resource pressure on this machine.

**1080 × 850**

| Trace | Rows | Initial response (ms) | Layout p95 (ms) | CPU (%) | GPU (%) | Active (MiB) | Hidden (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Observe | 400 | 609 → 625 | 12.0 → 12.5 | 0.146 → 0.163 | 0.14 → 0.15 | 249.7 → 246.5 | 240.8 → 234.6 |
| Observe | 6000 | 593 → 625 | 29.6 → 20.6 | 0.260 → 0.195 | 0.15 → 0.14 | 273.3 → 267.8 | 245.2 → 241.1 |
| Scroll | 400 | 578 → 610 | 11.7 → 10.4 | 2.708 → 2.352 | 0.53 → 1.01 | 267.0 → 266.5 | 279.2 → 277.6 |
| Scroll | 6000 | 578 → 563 | 28.0 → 23.5 | 4.063 → 3.785 | 0.42 → 1.02 | 289.2 → 287.0 | 299.5 → 304.5 |

**2080 × 1600**

| Trace | Rows | Initial response (ms) | Layout p95 (ms) | CPU (%) | GPU (%) | Active (MiB) | Hidden (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Observe | 400 | 594 → 594 | 13.1 → 10.8 | 0.130 → 0.147 | 0.21 → 0.21 | 297.3 → 294.9 | 286.0 → 287.6 |
| Observe | 6000 | 578 → 594 | 29.3 → 25.4 | 0.228 → 0.195 | 0.22 → 0.20 | 314.8 → 312.6 | 290.5 → 286.6 |
| Scroll | 400 | 625 → 609 | 16.2 → 15.8 | 3.875 → 4.167 | 0.71 → 0.71 | 312.3 → 309.9 | 325.7 → 321.8 |
| Scroll | 6000 | 641 → 594 | 35.6 → 28.2 | 4.165 → 3.875 | 2.03 → 1.01 | 327.9 → 332.0 | 334.9 → 340.4 |

With 6,000 rows, p95 through layout was lower in all four traces. The highest frame time per run improved in 19 of 20 pairs. The effect with 400 rows was smaller and mixed. At 1080 × 850 the 400-row observation increased by 0.5 ms. Initial response varied by trace and did not consistently improve. The 6,000-row list used 5.6 MiB less private memory during observation in the default window, but used 4.1 MiB more during large-window scrolling. GPU samples during the two short default-window scroll bursts were higher. An individual sample is a weak predictor of sustained use.

#### Why the process update changed

The first evaluation at 1080 × 850 showed slower 6,000-row updates. A separate transport experiment interleaved object, text and read-only buffer delivery within the same host. After warm-up, each method had 36 observations for 6,000 rows on the Windows 10 manifest. Median submission on the UI thread took 7.58, 2.17 and 0.25 ms respectively. Median time through layout was 20.0, 15.8 and 15.3 ms. Text keeps the existing ordered message path and leaves the worker's serialized data intact. The UI decodes only a metrics message for the active Resources view. The shipped code does not use a shared buffer. The version tables above come from a fresh 80 launches after the change.

#### Interaction checks

After warm-up, 100 opens and closes of the editor in one document, including cancellations during sample playback, resulted in 825 → 825 DOM nodes and 168 → 168 listeners after garbage collection. Retained script heap and backing storage measured 4680 → 4766 KiB. This isolates the editor from the cost of loading an external website.

The monitor fixture completed 1,000 hide and restore cycles at 30.0 ms p50 and 43.4 ms p95. Five full unloads released every test browser process. The median time to reopen after unloading was 433 ms.

A loopback page ran in a second private WebView2 controller inside the same hidden parent. The dashboard rejected a password, located a number, inspected it without changing the page, saved a disabled manual draft in an isolated profile, then read 2149 on replay. The native Windows fixture used an ordinary UI Automation window with simulated focus and lock state. It excluded a password, exposed just one allowed read to the agent, rejected the hidden write and reproduced a local change from 19 to 20 with the checkbox set. These checks cover the test targets. Physical pointing, third-party applications, real sites, installation, elevation, sign-in and other machines still require hands-on acceptance.

### Airkeep 1.14.0-preview.7 to preview.8

These Windows 10 x64 results compare the same synthetic snapshots in two isolated WebView2 test hosts. Each host used its own renderer and encoder with the native PerfLib GPU reader. The [test procedure](testing.md) covers the retained preview.7 binary and launch options. Do not mix the figures below with older PDH runs.

**1080 × 850**

| Trace | Rows | Encode (ms) | Layout p95 (ms) | CPU (%) | GPU (%) | Active (MiB) | Hidden (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Observe | 400 | 0.70 → 0.42 | 10.1 → 9.6 | 0.163 → 0.195 | 0.13 → 0.15 | 245.7 → 249.1 | 237.2 → 239.8 |
| Observe | 6000 | 7.20 → 3.20 | 33.9 → 27.6 | 0.260 → 0.228 | 0.13 → 0.15 | 273.6 → 269.7 | 246.2 → 241.3 |
| Scroll | 400 | 0.70 → 0.44 | 10.2 → 10.4 | 2.352 → 2.566 | 1.12 → 0.48 | 264.9 → 269.5 | 274.8 → 281.3 |
| Scroll | 6000 | 7.26 → 3.25 | 35.6 → 30.3 | 3.890 → 3.785 | 0.78 → 1.21 | 291.4 → 287.8 | 298.4 → 298.2 |

**2080 × 1600**

| Trace | Rows | Encode (ms) | Layout p95 (ms) | CPU (%) | GPU (%) | Active (MiB) | Hidden (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Observe | 400 | 0.70 → 0.43 | 12.6 → 11.3 | 0.163 → 0.146 | 0.19 → 0.22 | 294.5 → 298.7 | 289.3 → 286.2 |
| Observe | 6000 | 7.46 → 3.18 | 40.3 → 28.9 | 0.294 → 0.228 | 0.20 → 0.22 | 321.2 → 317.4 | 294.6 → 286.6 |
| Scroll | 400 | 0.72 → 0.45 | 14.8 → 16.7 | 3.202 → 2.779 | 1.89 → 0.80 | 312.9 → 323.4 | 322.8 → 326.7 |
| Scroll | 6000 | 7.68 → 3.31 | 41.4 → 37.6 | 5.186 → 4.167 | 1.42 → 2.45 | 339.7 → 333.4 | 345.1 → 341.8 |

Each cell reads preview.7 → preview.8. Each row represents five alternating pairs of fresh processes. Layout p95 uses nearest rank over 60 updates, from frame preparation through layout, excluding physical presentation. Encoding is the worker share of that time. Other columns use medians. Active and hidden memory show private committed MiB for the fixture and its WebView2 processes. These figures exclude the installed service and live collection.

Observation used twelve updates two seconds apart. Across both window sizes preview.7 missed 0 of 240 deadlines and preview.8 missed 0. Scrolling included an input event and a 110 ms interval each time. The short CPU and GPU samples depend on system load. Results on one machine cannot establish battery cost.

**Trade-offs.** The worker encoded frames faster in every pair. In the 6,000-row runs, private commitment fell by 3.6–6.3 MiB during updates. At 400 rows it rose by 3.4–10.5 MiB. The larger window at 400 rows also took 1.9 ms longer at p95 during scrolling. In that window the peak GPU engine during scrolling at 6,000 rows rose from 1.42% to 2.45%. The large-window hidden CPU reading after observing 6,000 rows rose from 0.152% to 0.216%. The test exercises a six-second hidden window, before the optional release of the renderer.

**First open.** The app loads 1,351,146 → 1,073,103 bytes of embedded interface resources on start and reaches 1,381,033 bytes on first opening the board. Resource size is separate from allocated RAM. Across twenty pairs at 1080 × 850, attaching the page through listener readiness took 129.2 → 126.8 ms. Time from fixture startup to posting the initial data was 673.1 → 677.1 ms. Only preview.8 also measured the page acknowledging its initial render, another 30.9 ms. These are separate medians. The editor loads when requested. Reopening after a full idle release took a median 521 ms across five accelerated trials.

**History and transitions.** In an independent Edge test with 6,000 processes, retained JavaScript heap plus backing storage after collection measured 9.08 → 5.46 MiB after four updates and 9.21 → 8.31 MiB after seventy. This smaller scope excludes the browser itself. A separate 1,280-update replay checked that leaving Resources freed process rows, history, icons and tree links.

A first animation pass increased median private commitment (387 → 500 MiB) during repeated navigation. Keeping the moving cursor on the rail and tinting the title and metric icons in place gave 372 → 391 MiB in a fresh comparison. Each comparison alternated two 100-cycle runs per version. The first transition in each of eight tests from Settings to Overview finished in 232–416 ms. The 32 repeat navigation trials after first paint took 10.0 ms to dispatch a click and 198.0 ms to finish the last local animation, with p95 at 216.0 ms. The four longest first transitions were the first page in each browser session. These timings describe the browser timeline.

In a stress test with 1,000 hide and restore cycles, the number of page elements stayed at 263 and WebView2 used five processes at each checkpoint. Private committed memory for the fixture and renderer group started at 360.7 MiB, peaked at 433.6 MiB among the checkpoints and ended at 426.2 MiB. This run cannot rule out gradual growth. The median time to layout was 31.6 ms and p95 was 43.6 ms.

### Airkeep 1.14.0-preview.1 to preview.7

These local Windows 10 x64 trials used the retained preview.1 fixture and the preview.7 fixture. Each used its own UI and compact encoder. The runs used the same PDH GPU meter, including its private allocation, with the same 2080 × 1600 parent window, the same synthetic processes and the same process ordering. The [test procedure](testing.md) explains how to verify the retained fixture and resume runs. All timings exclude presentation on a physical monitor, live collectors and Windows sign-in.

| Trace | Rows | Ready (ms) | Layout p95 (ms) | CPU (%) | GPU (%) | Active (MiB) | Hidden (MiB) | Frame (KiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Observe | 400 | 657 → 656 | 10.9 → 11.3 | 0.146 → 0.146 | 0.20 → 0.20 | 345.7 → 341.0 | 342.8 → 337.2 | 40.7 → 31.3 |
| Observe | 6000 | 657 → 656 | 37.8 → 30.4 | 0.293 → 0.212 | 0.20 → 0.20 | 385.7 → 368.1 | 350.1 → 346.1 | 482.1 → 341.2 |
| Scroll | 400 | 672 → 625 | 12.2 → 11.0 | 2.500 → 2.441 | 3.19 → 3.44 | 368.1 → 363.6 | 373.1 → 369.6 | 40.7 → 31.3 |
| Scroll | 6000 | 656 → 656 | 37.2 → 30.7 | 3.404 → 3.488 | 3.19 → 3.45 | 401.3 → 385.2 | 395.2 → 384.2 | 482.1 → 341.2 |

Each trace and row count used five alternating pairs of fresh processes. The p95 column uses nearest rank over 60 updates per version and includes encoding, transfer and layout. Other values are medians. Observation updates ran every two seconds for 24 seconds per launch. Across the two list sizes, preview.1 missed 0 deadlines out of 120 and preview.7 missed 0. The scroll test adds an input event and a 110 ms pause after each update. CPU is normalized over all logical processors. GPU uses the busiest engine in the fixture process group per sample. Short intervals are sensitive to other activity on the PC.

In the six-second hidden intervals after observation, median CPU moved from 0.0866% to 0.1515% with 400 rows and from 0.0866% to 0.1515% with 6000 rows. Each value comes from five short samples. Background costs on a battery-powered device still need a longer observation period.

#### Window size and startup

In a separate 40-launch test, the same preview.7 binary ran with two parent sizes. Both used the lightweight GPU meter via PerfLib. Only compare sizes within this series. The earlier series measures the two interfaces using the same PDH meter. The 1080 × 850 case uses the initial logical size at 100% scale before work-area and frame adjustments. Memory is private commitment of the host and its WebView2 processes. This includes runtime caches and can include pages outside physical RAM. The hidden samples precede full release.

| Rows | Window | Ready (ms) | Layout p95 (ms) | CPU (%) | GPU on scroll (%) | Active (MiB) | Hidden (MiB) |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 400 | 1080 × 850 | 657 | 9.7 | 0.163 | 0.52 | 244.5 | 233.2 |
| 400 | 2080 × 1600 | 656 | 10.8 | 0.163 | 0.91 | 298.0 | 293.6 |
| 6000 | 1080 × 850 | 656 | 29.1 | 0.244 | 0.98 | 272.9 | 245.2 |
| 6000 | 2080 × 1600 | 672 | 31.2 | 0.261 | 2.14 | 319.7 | 297.9 |

The table uses observation samples apart from the GPU column. Across 20 starts at 1080 × 850, median time to the end of the readiness checks was 650.0 ms. Parent, environment and controller creation accounted for 485.4 ms, attachment through the page ready signal took 131.1 ms, and test-only checks added 34.6 ms. These higher-resolution phase medians are independent. The version comparison uses the original system tick timer for both builds.

In the 100-cycle check with 400 rows, median time back to layout was 27.9 ms and p95 was 34.2 ms. All five accelerated unloads released the isolated window's browser processes. Median return after full release took 477.0 ms. Another open surface in the app can keep shared processes alive.

An additional 1,000 cycles after warm-up gave a p95 of 33.1 ms. At the 11 checkpoints, private commitment ranged from 4.9–5.1 MiB for the host and 339.9–412.7 MiB for the browser group. Host handles went from 256 to 255. Element counts went from 251 to 251. The results are specific to this fixture and runtime.

#### Collector overhead on this PC

Five fresh processes per path ran CPU, physical disk and GPU sampling without a vendor library or installed service. The median change in private commit was 0.96 MiB in the lightweight path and 51.95 MiB with the full PDH path. Opening detailed counters during the trial raised the median to 51.94 MiB. The full catalog can stay allocated for the rest of that process. This experiment isolates the sampler and cannot establish total memory savings for a live installation.

Across 35 back-to-back comparisons of local GPU Engine counters, the maximum difference in peak utilization was 0.003 percentage points. Both readers saw matching engine groups in 35 of 35 snapshots. Real workload and provider availability vary. A missing provider or an incomplete disk sample can switch the application back to PDH.

### Ranking experiment with preview.1

`tests\air-cost.cmd` uses the project's existing MSVC environment and a local Rust compiler (set RUSTC to a compatible x64 MSVC rustc). Run it after a current QA build. The reference resources in build/airkeep/base.res are rebuilt from the pinned local revision of the previous preview. Preparing the reference needs the three local commits named in tests/upgrade.js. Run `python tests/air-cost.py rust` to alternate five pairs per workload. Input triples, ranking checksums, transport, 400 and 6000 process workloads and the hidden WebView are shared. The Rust probe is limited to the ranking kernel. It is not a Tauri benchmark. CPU, private committed bytes, per-process peak GPU engine, scroll work and direct layout acknowledgements are sampled. The near-start and hidden intervals are short and the window is offscreen. Timing is not a measure of a displayed frame or a long-term idle budget.

Sorting saved a small fraction of a millisecond on the larger workload. Airkeep keeps the existing C++ host for this preview. A larger change needs end-to-end measurements, including UI costs.

| Rows | Ranking kernel | Ready (ms) | Rank (ms) | Layout p95 (ms) | Scroll p95 (ms) |
| ---: | --- | ---: | ---: | ---: | ---: |
| 400 | C++ | 610 | 0.0059 | 15.6 | 0.5 |
| 400 | Rust | 609 | 0.0036 | 15.8 | 0.5 |
| 6000 | C++ | 625 | 0.2072 | 84.0 | 0.3 |
| 6000 | Rust | 641 | 0.0635 | 86.9 | 0.3 |

Windows 11 and physical device testing are pending. The [platform probes](../../labs/airkeep-platform/README.md) describe provider boundaries and the verified Linux subset. Native access to system services, process control, windows, power, GPU and persistent history must be implemented and verified separately on each operating system.

## Measured UI costs

Windows 10 x64, 1.14.0-preview.1. The left value uses 1.13.9-preview.2 resources and object-form process frames. The right uses Airkeep and compact frames. Both use the same test host. Each row represents five alternating pairs of fresh WebView2 processes and 12 updates per launch. The synthetic rows share 100 program names. Run `python tests/air-cost.py candidate` for scrolling and add `--steady` for the two-second interval. Use separate output files when rerunning with a different build.

| Trace | Rows | Ready (ms) | Frame (KiB) | Layout p95 (ms) | CPU (%) | GPU (%) | Active (MiB) | Hidden (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Observe | 400 | 625 → 625 | 91.9 → 40.7 | 17.8 → 11.0 | 0.52 → 0.16 | 1.48 → 0.19 | 351.8 → 351.4 | 341.3 → 347.4 |
| Observe | 6000 | 610 → 641 | 1395.2 → 482.1 | 83.0 → 39.6 | 0.46 → 0.32 | 0.16 → 0.20 | 383.3 → 389.7 | 344.6 → 351.6 |
| Scroll | 400 | 610 → 609 | 91.9 → 40.7 | 14.4 → 11.1 | 3.96 → 2.71 | 8.14 → 3.33 | 373.1 → 369.3 | 387.0 → 377.3 |
| Scroll | 6000 | 625 → 625 | 1395.2 → 482.1 | 81.2 → 36.9 | 4.84 → 3.65 | 2.06 → 3.18 | 406.4 → 399.5 | 395.6 → 397.4 |

Ready measures host startup to the first ready message. Layout includes preparation, delivery and forced layout, excluding physical presentation. It is the nearest-rank 95th percentile of 60 deliveries. Other values are medians. CPU is normalized across logical processors. GPU is the busiest observed engine for the test process group. Active and hidden columns use private committed memory for the host and its WebView2 processes. The values include runtime caches and do not measure free physical RAM.

The observation trace ran for 24 seconds with three active samples and a six-second hidden sample per launch. Airkeep missed 0 of 120 two-second deadlines. The rapid trace adds a scroll action after each update. Short CPU and GPU samples can vary between runs. A local reduction in payload or layout time does not imply a lower startup time or memory use.

The standard 400-row test completed 100 hide and restore cycles. Its median return to layout was 29.8 ms and p95 was 44.8 ms. Five accelerated Overview release cycles ended with no remaining fixture WebView2 processes. A fresh return then took a median 0.57 s. Release is opt-in. Shared WebView2 processes may stay alive when another surface is open.

An additional 1,000-cycle trial after warm-up sampled private memory every 100 cycles, three seconds after hiding. The host ranged from 5.3 to 5.7 MiB. WebView2 ranged from 334.5 to 389.8 MiB. Host handles changed from 256 to 255. DOM element counts were 252 and 252. This fixture is specific to one browser runtime, viewport and workload.

### Loading the embedded page

A second experiment held the UI and compact frames constant. Five pairs per size compared the old single HTML navigation with the split loader during development. In preview.1 the main window navigated to inert markup and CSS, then ran the embedded scripts once for that navigation. Both columns of the comparison above use that loader. The later preview sends just the shell and initial background in the navigation, then applies the stylesheet with the scripts before rendering. The numbers below are an in-development A/B test in an offscreen WebView2, excluding application collectors and the Windows sign-in sequence.

| Rows | Ready (ms) | Active (MiB) | Hidden (MiB) |
| ---: | ---: | ---: | ---: |
| 400 | 1328 → 687 | 436.7 → 367.5 | 449.1 → 371.7 |
| 6000 | 1266 → 688 | 464.5 → 401.4 | 466.4 → 396.2 |
