[Airkeep](../../README.md) / [Monitor](monitor.md) / [Русский](diagnostics.ru.md)

# Diagnostics and temporary settings

Open **Optimizer → Diagnostics**. Each tile changes the graph and the breakdown below it. Pick 1, 5 or 15 minutes. Move the pointer across the chart or focus it and use the arrow keys, Home and End.

| View | What to look for |
| --- | --- |
| **This PC** | Check available physical RAM, committed memory as a share of the Windows commit limit and the duration of a high load. Switch the Windows process list between RAM and CPU. Select a row to search for its executable in Resources. |
| **WSL** | Windows reports a working set for the virtual machine. It already includes guest memory. Docker may share it. A generic vmmem reading can include other VMs. Choose a distribution to inspect it. |
| **Airkeep** | Compare private allocations, CPU and base sampling time. The table separates the monitor, its Windows service and processes in the shared dashboard and notification panel WebView2 environment. Each process counts once. An active site editor or site workflow adds a separate **Automation browser** row. Very short sessions can fall between samples. If a browser process is missing, the total is shown as unavailable. Unrelated browsers are excluded. |

**Memory and CPU.** Private allocations can be paged out. Working sets can share pages, so the total on the Airkeep tile counts private allocations. Missing components can make the total unavailable. CPU is a percentage of the whole computer. Guest RSS can count shared pages multiple times. Linux CPU adds the lifetime averages from `ps` and can exceed 100%.

**Sampling.** Base sampling time covers Windows counter collection and the process snapshot. It excludes chart rendering and Linux commands. The diagnostic window holds up to 15 minutes of numeric samples in memory, normally about three seconds apart. A failed reading or a gap longer than 15 seconds breaks continuity. A dash means a counter is unavailable. Starter samples, held distributions and Docker-managed guests can have missing counters.

**Slow pages.** Open **Airkeep → UI processing** after visiting a few pages. For the last five minutes in this window you can compare update counts, average and peak processing times and the number of updates that took at least 50 ms. The meter times the synchronous JavaScript handler. Probe time, transport, later layout and the final screen paint fall outside this measurement. Timing buckets keep numbers only and disappear when the window is destroyed. A single slow update on opening a page can skew a short sample.

**Running with probes paused.** A guest that was manually stopped can be running again outside Airkeep while a hold is still active. The Windows VM reading remains available. Check the hold in the distribution view. Resume automation only if you intend to re-enable its automatic actions.

## Memory while minimized

Enable **Settings → Resources → Release minimized Overview** and select 1, 5 or 15 minutes. After this interval Airkeep checks whether the minimized window can release its WebView. The initial delay is five minutes. A draft, terminal, selection or pending operation can postpone release. This is off by default. Overview and its scroll position return when you restore the window. Opening it again takes a little longer. An active notification panel can keep part of the shared WebView2 environment in memory.

Other pages, terminal and file browser sessions, drafts, open prompts, paused updates and active trials keep the window in memory. Monitoring and automation continue independently. Manual distribution stops stay in effect.

## Turn a reading into an action

In **Optimization → Diagnostics**, look below the three charts for a starting point. Airkeep considers system drive space, RAM and CPU load, the shared WSL VM, its own memory costs and sign-in time. Missing values appear as dashes.

Under **Tools**, choose an area. On narrow screens, open the current tool name to see a grouped list or use the arrows to step through adjacent tools.

- In **App load**, switch between CPU and RAM. Open a row to filter the process list and select a specific process before testing a priority change. In **Startup**, save a sign-in baseline and compare it after the next normal boot.
- In **Startup**, choose **Check for duplicates** to compare known executable paths across enabled sign-in sources. A match can have different arguments or trigger conditions. Inspect the entries in **Startup**, and review the Airkeep queue on the board if it is listed. Nothing is disabled by the check.
- In **Power**, choose **Read plans** to see the actual Windows plans, which may include just one entry. If another plan shares the current or target plan name, the choice is disabled. A confirmed change persists after exit. Quick restore is available in the same session until an external change is detected.
- In **WSL memory**, estimate a limit and the remaining Windows budget. Open shared settings, choose **Fill in** and check the difference before applying. The new value affects the entire WSL 2 VM after you restart it yourself.
- The **Airkeep** group shows app and workflow costs, the option to release a minimized Overview, motion and transparency settings and memory alert thresholds.
- In **Before and after**, take a reading, change one setting, return to a similar workload and take a second reading. Compare the available one-minute CPU average, available RAM, WSL working set, private Airkeep memory and free disk space. Readings stay in this window until cleared. A difference alone cannot establish cause.

1. Use **Set baseline** under Diagnostics. Keep the same workload and power source.
2. Choose **Try slower updates**. An interval of 5 or 10 seconds is offered only when it is slower than the current one. Set 5, 15, 30 or 60 minutes and review the number of UI updates you would skip. The core monitor, terminal stream and workflow timers continue.
3. Compare available RAM and CPU at 30 and 120 seconds. A missing reading stays blank. Use **End early** or wait for expiry. A startup comparison needs enough comparable sign-ins. A Windows update or different workload can distort the result.
4. To try a process priority, use an expendable background process you own. Lowering priority can slow that work. A separate helper watches the original process handle and restores only the applied value. Changing the priority again, ending the process or reusing its PID must never overwrite a later decision. A priority trial does not change processor affinity.

## Review temporary files

![Selecting files before review](../airkeep-cleanup-light.png)

**Cleanup** checks old files in your local profile. Choose where to look first.

| Category | Location | Minimum age |
| --- | --- | --- |
| Temporary and logs | `.tmp` and `.log` directly in `%LocalAppData%\Temp` | 7 days |
| Subfolders | Same file types up to two levels down | 30 days |
| Traces | `.etl` and `.blg` directly in Temp | 30 days |
| Crash dumps | Names like `app.exe.123.dmp` in `%LocalAppData%\CrashDumps` | 30 days |

Only the two categories in the first row are on by default. Both creation and modification times must meet the age limit. Downloads, links, hidden, protected, busy and empty files are skipped. The scan limits include 80,000 entries, 256 subfolders, 1,024 candidates and a path length budget. Look for a partial result notice. Files may still be useful for recovery or diagnostics. Check paths or use the Explorer button to locate a file before making changes.

- Select individual rows or a category. Remove anything you need from the selection. Nothing is marked for deletion by default.
- **Review deletion** lists the full selection including files outside the current filter. A scan lasts 15 minutes. A confirmation lasts three. Airkeep verifies the operation, path, identities of directories and files, and file metadata again on apply. Review a new selection to change the operation.
- **Compress** and **Decompress** toggle in-place NTFS file compression. Filter items with the same compression state, from 64 KiB to 256 MiB each and up to 1 GiB in total. Savings depend on content and the operation requires some free working space. The report compares allocated bytes for processed files. To reverse the change, scan again, select the same eligible files and confirm the opposite operation.
- **Deletion is permanent.** Cancelling stops remaining work. Earlier successful deletions stay deleted. The report separately shows the size of removed files and available space on that volume before and after the operation. Missing readings stay unknown. Actual free space may differ due to filesystem allocation, compression or concurrent writes.
- A storage alert on the board starts as a disabled draft. A local MCP proposal using `pulse_storage_watch` also needs review. It can log or notify. It carries no file selection or permission to delete.

## Understand disk usage

**Storage** inspects a chosen folder on a local fixed drive. Folder totals count logical bytes and each hard-linked file once. Each level shows its largest subfolders and any files among the top 200, with percentages relative to the open folder. The total includes files outside that list. Select a folder to go deeper or choose **Up** or **Root**. Other views show the largest files, identical copies and installed applications. Publisher estimates from Windows can exclude app data. Missing estimates mean unknown.

The first scan reads metadata. Enable duplicate comparison explicitly to read file contents. Size and short samples from the beginning and end narrow the candidates. Only a full byte comparison establishes a match. Results have bounds, including 80,000 entries, 2 GiB of comparison reads and 200 large files. If a large comparison would exceed the remaining budget, Airkeep can still compare smaller groups. A partial result may miss duplicates. Inaccessible entries can understate totals. Opening a location selects it in Explorer. This view cannot delete duplicates or uninstall apps.

**Keep** records a group of visible copies for review. Expand the list to see your choice alongside its matches. Changing a filter cannot add unseen paths. Hiding a member clears that group’s choice. Sizes are logical bytes. Choices last until the next scan and leave files untouched.

Windows and Linux report different layers. Removing packages frees space in the guest filesystem. Returning unused blocks and compacting a stopped VHDX are separate actions. See [WSL and Docker](wsl.md).

## Test a memory alert

Open **Memory pressure rule**. Select a preset or edit the RAM threshold (50–99%), duration (10–600 seconds) and minimum time between alerts (60–3600 seconds). The preview counts sustained episodes and how many could alert after the cooldown. A new episode requires memory to fall five percentage points below the threshold or an interruption in measurements.

The preview runs locally as you edit. Select **Save** and confirm to change the notification rule. If the threshold is met at the start of the displayed window, earlier activity is unknown. A trial or snooze can suppress a real alert.

## Linked plots and events

Open History and move across the plots to compare times. Events reuse the existing samples of processes, distributions, services and operations. A marker indicates an observation and does not establish a cause. Events may be grouped, skipped between samples or unavailable with history off. Keep up to 300, 1,000 or 2,200 events for 1, 7 or 30 days respectively. These limits apply to the event list. The [inbox](windows-notifications.md) is a separate store.

## History and agents

**History** is optional. While enabled, it records a sample each minute for two hours and retains the highest RAM observation in each older half hour for up to 30 days. Choose RAM, CPU, WSL or network. A bar represents the highest **retained** reading for that metric in the interval. Older CPU, WSL and network peaks may be absent. Select a bar for the time, profile and leading processes. Turning off recording and clearing saved history are separate actions.

[Local MCP clients](access.md) can test thresholds and read a numeric comparison when access is enabled. A client with separate action-request permission can propose a temporary refresh interval. Airkeep requires local review.
