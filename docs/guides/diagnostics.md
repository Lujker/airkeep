[WSL Pulse](../../README.md) / [Monitor](monitor.md) / [Русский](diagnostics.ru.md)

# Diagnostics and temporary settings

Available in the 1.13 preview. Open **Optimizer → Diagnostics**. Each tile changes the graph and the breakdown below it. Pick 1, 5 or 15 minutes. Move the pointer across the chart or focus it and use the arrow keys, Home and End.

| View | What to look for |
| --- | --- |
| **This PC** | Check available physical RAM, committed memory as a share of the Windows commit limit and the duration of a high load. Switch the Windows process list between RAM and CPU. Select a row to search for its executable in Resources. |
| **WSL** | Windows reports a working set for the virtual machine. It already includes guest memory. Docker may share it. A generic vmmem reading can include other VMs. Choose a distribution to inspect it. |
| **Pulse** | Compare private allocations, CPU and base sampling time. The table separates the monitor, its Windows service and processes in the shared dashboard and notification panel WebView2 environment. Each process counts once. It excludes unrelated browsers and separate browser workflow sessions. |

**Memory and CPU.** Private allocations can be paged out. Working sets can share pages, so the total on the Pulse tile counts private allocations. Missing components can make the total unavailable. CPU is a percentage of the whole computer. Guest RSS can count shared pages multiple times. Linux CPU adds the lifetime averages from `ps` and can exceed 100%.

**Sampling.** Base sampling time covers Windows counter collection and the process snapshot. It excludes chart rendering and Linux commands. The diagnostic window holds up to 15 minutes of numeric samples in memory, normally about three seconds apart. A failed reading or a gap longer than 15 seconds breaks continuity. A dash means a counter is unavailable. Starter samples, held distributions and Docker-managed guests can have missing counters.

**Slow pages.** Open **Pulse → UI processing** after visiting a few pages. For the last five minutes in this window you can compare update counts, average and peak processing times and the number of updates that took at least 50 ms. The meter times the synchronous JavaScript handler. Probe time, transport, later layout and the final screen paint fall outside this measurement. Timing buckets keep numbers only and disappear when the window is destroyed. A single slow update on opening a page can skew a short sample.

**Running with probes paused.** A guest that was manually stopped can be running again outside Pulse while a hold is still active. The Windows VM reading remains available. Check the hold in the distribution view. Resume automation only if you intend to re-enable its automatic actions.

## Memory while minimized

Enable **Settings → Resources → Release minimized Overview** to let Pulse check after five minutes whether the window can release its WebView. This is off by default. Overview and its scroll position return when you restore the window. Opening it again takes a little longer. An active notification panel can keep part of the shared WebView2 environment in memory.

Other pages, terminal and file browser sessions, drafts, open prompts, paused updates and active trials keep the window in memory. Monitoring and automation continue independently. Manual distribution stops stay in effect.

## Measure a change

1. Select **Set baseline** to compare a manual change. Alternatively, open **Trial settings**. Starting a trial captures the baseline for you.
2. Select a slower refresh interval or another saved profile. Choose 5, 15, 30 or 60 minutes. Inspect the proposed changes, then confirm locally.
3. Inspect **Before and after** at 30 and 120 seconds. Values are differences from the initial reading. Positive available RAM means more headroom. A lower Pulse CPU reading is a decrease in percentage points. Other workloads can affect both. A missed check stays blank.
4. Use **End early** or wait for the timer. The time in the status bar brings you back to the trial. A manual profile change takes precedence over automatic restoration. Exiting the monitor discards temporary settings.

A slower refresh reduces Overview and Resources updates. The base monitor, automation timers and terminal stream continue. A temporary profile may skip future launches. It leaves running processes and services alone. Skipped launches do not run retroactively. A profile return waits for a busy operation to finish.

## Test a memory alert

Open **Memory pressure rule**. Select a preset or edit the RAM threshold (50–99%), duration (10–600 seconds) and minimum time between alerts (60–3600 seconds). The preview counts sustained episodes and how many could alert after the cooldown. A new episode requires memory to fall five percentage points below the threshold or an interruption in measurements.

The preview runs locally as you edit. Select **Save** and confirm to change the notification or temporary Eco policy. If the threshold is met at the start of the displayed window, earlier activity is unknown. A trial or snooze can suppress a real alert.

## Linked plots and events

Open History and move across the plots to compare times. Events reuse the existing samples of processes, distributions, services and operations. A marker indicates an observation and does not establish a cause. Events may be grouped, skipped between samples or unavailable with history off. Keep up to 300, 1,000 or 2,200 events for 1, 7 or 30 days respectively. These limits apply to the event list. The [inbox](windows-notifications.md) is a separate store.

## History and agents

**History** is optional. While enabled, it records a sample each minute for two hours and retains the highest RAM observation in each older half hour for up to 30 days. Choose RAM, CPU, WSL or network. A bar represents the highest **retained** reading for that metric in the interval. Older CPU, WSL and network peaks may be absent. Select a bar for the time, profile and leading processes. Turning off recording and clearing saved history are separate actions.

[Local MCP clients](access.md) can test thresholds and read a numeric comparison when access is enabled. A client with separate action-request permission can propose a temporary refresh interval. Pulse requires local review.
