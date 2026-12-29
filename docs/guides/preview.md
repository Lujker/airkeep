[Airkeep](../../README.md) / [Русский](preview.ru.md)

# Airkeep 1.15.0-preview.1

This local Windows x64 preview includes an offline demo that works without installation. The public website and stable update channel may carry a different version.

1. Open [optimization tools](diagnostics.md), check for duplicate startup paths, inspect memory use and compare two readings under the same load. Reading Windows power plans and scanning for temporary files require explicit actions.
2. In Cleanup, review the entire selection, including filtered-out rows. On supported NTFS files you can try compression or restore the uncompressed state. Deletion is irreversible. Explore the UI in the demo without accessing your disk.
3. Try [run inputs](inputs.md). Choose a period and a source, inspect the result and repeat with different inputs. For MCP, use the matching client skill included here.

After an in-place upgrade, check **Settings → Permissions**. If the optional helper is installed, updating its trust for the changed executable may require local UAC confirmation.

## Upgrading from earlier releases

Airkeep brings Windows monitoring, WSL management, diagnostics and the automation board together. You can upgrade from WSL Pulse 1.12.4 using the built-in update check. The executable keeps the name `WslPulse.exe` for existing shortcuts and tools. Save a settings copy in the upgrade wizard.

**Want a look before installing?** Open the [Airkeep tour](https://lujker.github.io/wsl-pulse/), select a section and switch themes. Select any screenshot to enlarge it. All data is fictional.

Open the [interactive demo](https://lujker.github.io/wsl-pulse/demo.html#en/home) in a browser or download and extract the [offline demo](https://github.com/Lujker/wsl-pulse/releases/latest/download/Airkeep-Demo.zip). Open **Airkeep-Try.html** in a browser with JavaScript to explore the board, review a sample cleanup or answer an inbox question. Edits live only in the open page. Switching languages or reloading resets the example. The file cannot send a command to Windows, WSL or Docker.

In **Airkeep-Try.html** choose **Jump to… → Step debugger**. Pick Typical or Offline, preview the route, then step back and forward. The walkthrough embeds native traces for the original Network check. Edited graphs require the app. In Space map open Projects and select demo.tar. Filter the inbox by Canvas, then review the local check under Channels.

Open **Airkeep-Practice.html** in the same folder for six MCP exercises. The lesson works without an agent, key or access to your computer. Reset returns **Airkeep-Try.html** to Overview.

For a direct example, append one of these fragments to **Airkeep-Try.html** in the browser address bar.

| Example | Fragment |
| --- | --- |
| Finding a website section | `#en/actions/tour` |
| Moving between tabs in one Windows window | `#en/actions/tabs` |
| Waiting for a value to change | `#en/actions/wait` |
| Instructions for an agent | `#en/settings/skill` |
| Optimization tools | `#en/toolbox` |
| Run inputs | `#en/parameters` |
| Cleanup | `#en/storage` |

[Download the airkeep-mcp skill](https://github.com/Lujker/wsl-pulse/releases/latest/download/Airkeep-MCP-skill.zip) or find it in the `skills` directory beside the program. If your client supports skills, import the entire `airkeep-mcp` folder. Configure [the connection and agent permissions](discovery.md) separately.

## How an agent finds the steps

- Try **MCP → Whole site** or **Selected window** in the [offline example](discovery.md). Review the discovered route and import it. A live client needs separate permission for navigation and a timed share.
- In **Settings → MCP → Guide**, find the bundled `airkeep-mcp` skill folder and three prompts to copy. Connect the server separately. Keep the key out of chat.
- Check [bindings for a saved connection](connections.md). Compare a missing element with a suggested replacement. Verify the result or undo the change.
- Choose a result condition and deadline. Check run history for an explanation if it fails. Waiting does not repeat the preceding command.

## Recording and reviewing actions

- [Try the agent walkthrough](discovery.md) for a website or a Windows window. Choose **Show sample response** in the example. No key or external client is needed.
- Seek through the action timeline, change the pace and check delays. Visual rehearsal sends no commands to your target.
- Expand a connected action card on the board. Select a row to edit that step directly.
- In **Settings → MCP**, separate action access from general summary access. Set permissions and choose actions per client. Approve each interface session locally.

## Websites and apps

- Open **Automations → Website or app**. Choose **Try an example** for an offline rehearsal. In the extracted kit, **Airkeep-Try.html → Jump to… → Website or app** opens the same practice screen. Use `#en/actions` for the sample website, `#en/actions/windows` for the Windows example, `#en/actions/choose` for the target picker or `#en/actions/review` for the final review. Add the fragment to the local file URL. These four links use only demonstration data.
- Pick a page element in a temporary private browser. Selection leaves the element untouched. **Use site** switches to live interaction when authorized. In Windows, choose an open app, highlight it or a control, then record supported button presses if needed. Live clicks affect the site or app.
- Move the [actions](connections.md) into order, check availability without running them and name the last numeric result for the board. Review any warning about ambiguous targets. The connection is saved locally when you confirm. New workflows start disabled. Editing an existing block leaves the board draft open for review.
- In **Settings → Connections → MCP access**, choose the actions agents can use and optional aliases. A [local client](access.md) can assemble and check a draft. It cannot observe or record your input with these tools. Real execution has separate permissions.

![Practice with four website actions](../airkeep-actions-light.png)

### Interface and resource usage

- The opening card shows the latest CPU, memory and WSL readings when available. The board editor loads on the first visit to Automations.
- A small marker follows the current section. Moving a widget slides its neighbors into place. Data refreshes leave them still. Turn motion off to skip the transitions.
- Select **Simulate** on the board. The strip below the toolbar tracks completed simulated steps. Moving dashes mark the active connection. The simulation clock stops at a breakpoint or when you leave the tab. Actual jobs continue independently.
- In **Settings → Taskbar**, drag a group directly on the Airkeep bar preview. Alt with an arrow moves the focused group. Alt + Home and Alt + End place it first or last. The live CPU and memory meters open their respective charts. Bar shortcuts leave unsaved edits in place.
- In the [desktop lab](desktop-lab.md), browse the central activity tile with the wheel, arrow keys or the controls in its preview. The lab runs on sample data.

## Before running either package

1. Keep the installer for the version you use today. When upgrading an existing installation, you can select **Save an encrypted settings copy before replacing files** in the Airkeep installer, including when upgrading from 1.12.4. Choose a new `.pulse` filename on a local disk. Cancelling or failing verification pauses replacement. After the upgrade, review that file under **Settings → General → Backup and transfer** in the same Windows account. The copy excludes permissions, connection keys and WSL disks. A layout JSON contains only interface settings. Back up important Linux data separately.
2. Check the SHA-256 of `Airkeep-Setup-x64.exe` or `Airkeep-Portable-x64.zip` against the manifest supplied with that exact build. The files are unsigned. A matching digest only verifies that you have the same bytes as that manifest.
3. Both packages use the current Windows account's saved settings, even when launched from a different folder. Use a disposable Windows account or VM for an isolated trial. A monitor can run saved automations. Avoid two simultaneous monitors.
4. For an upgrade, finish open drafts and terminal sessions. Exit the monitor from the tray. Install under the same Windows account and keep the existing folder. Leave running distributions alone.
5. Start normally. Check your language, widgets, held distributions, startup entries and board before saving any changes. If you use the optional helper, review **Settings → Permissions**. Authorizing a changed executable requires **Update permissions and service** and a UAC prompt. Installation grants no extra scopes.

## Acceptance walk-through

| Try | Expected behavior |
| --- | --- |
| Select **System**, **Light** or **Dark** under **Settings → General** | The current view updates. A manual choice survives restart. System follows Windows. Check your preferred scaling and reduced motion. |
| Drag a widget on **Overview** | Its new position survives reopening. A PC without WSL still has Windows charts, processes and settings. |
| Inspect a spike in **Resources** | Pick a time on a chart. Inspect process events around the sample when available. Pause the event list, read it and resume. A reused PID must lose its old selection. |
| Review **Startup apps**, **Services** and **Environments** | Check native sources, delays, reasons for unavailable actions and held distributions. A visit should never start a stopped guest. Use a disposable guest for stop and resume tests. |
| Open **Automations → Editor** | Expand Windows and one environment. Select a line to inspect its condition and delay. Simulate a workflow, change a draft and revert it. Verify existing order and timers. Check [earlier bindings](automation.md) if present. |
| Open **Optimizer → Diagnostics** and **Actions** | Compare the PC, WSL and Airkeep. A short interval or missing data should be explained. [Measure a limited change](diagnostics.md) on a disposable workload. |
| Inspect **Cleanup** and **Storage** | Check the exact path and amount. Cancel before deleting anything. Compare files only in a local test folder. Deletion is permanent. |
| Open the bell or press **Alt+N** | Filter by source, pin a message and check recovery. Test one trusted [MCP client](agent-notifications.md) only if desired. Replies give no permission to execute commands. |
| Enable **Settings → Taskbar → Airkeep bar** | Check the three groups, the selected monitor and replies. Press Escape, test a full-screen window and turn the bar off again. The Windows taskbar must remain accessible. |

![A workflow with a selected connection](../airkeep-board-dark.png)

In the [inbox](agent-notifications.md) try the project filter and **Read matches**. With a saved channel, [Check locally](automation.md#outgoing-channels) verifies the test request without sending a message.

## Read the evidence

Airkeep starts with a lightweight sampler on supported Windows systems. Opening a CPU, memory or disk detail chart requests additional system counters. Their memory can stay allocated until the monitor exits. If a required source is missing, Airkeep falls back to the existing full sampler. The service can collect history without opening the window.

Go to **Optimization → Diagnostics → This PC** and scroll to Observations. Airkeep compares the working set of the same process across three consecutive blocks of 2, 5, 20 or 60 one-minute readings. It reports sustained growth of at least 128 MiB and 20% from the initial median. A rising working set alone cannot establish a leak. Missing minutes and changed process lifetimes break the series.

- **CPU spikes** require three excursions to at least 15% separated by drops below 8%. Background activity requires at least 3% CPU in 80% of readings while a different process owns the foreground window, with at least six readings. Locking the desktop can limit coverage.
- **Hangs and startup delays** use available Windows events from the past 24 hours. The view examines up to 24 events per channel and shows up to three groups of each kind. The time opens nearby history. The name searches for currently running matches. The original process may have exited.
- **WSL** shows changes of at least 32 MiB between available measurements of the same virtual disk during the session. Allocated VHDX bytes can differ from Linux file-system usage.

With **Local resource history** enabled, new numeric half-hour totals are kept for up to 30 days alongside existing records. In History, select a range to compare its two halves. Each average shows the number of minutes observed. Differences require at least 50% coverage on both sides. The last half-hour can be incomplete. Older RAM-peak samples remain separate. Clearing history clears these totals and the local event log. Detailed resource charts have a separate cache.

Per-process observations stay in session memory. With history off, only measurements from the open PC diagnostics view feed them. Up to 512 processes are considered. The service list opens from repeated events. A start within two minutes of a stop counts as a restart, including intentional restarts.

## Disk space

Under **Optimizer → Storage**, choose a local folder. Folder tiles open the next level. File tiles show details. Other includes smaller entries and hidden rows. A partial scan only maps the counted data. The largest and unchanged (180 days) lists show up to 200 paths each and can overlap. Modification time cannot establish when someone last used a file.

The separate duplicate check reads up to 2 GiB and verifies matches byte by byte. The extra-copy estimate keeps one visible path per group. These reports leave the original files in place. Actual free space also depends on compression and other activity.

Use **Save baseline** before maintenance and **Compare now** afterward. The comparison uses the latest observed free space and matching virtual disk identities in this session. Run **Analyze space** separately in Docker before and after maintenance for a comparable pair. Missing readings stay blank. Use the startup shortcut on an installed app to check matches and verify the executable before changing a setting.

Under **Cleanup** no files are preselected. Filters apply across pages. Exclusions last until the next scan. Review includes all selected files, including those outside the current filter. Permanent deletion only accepts revalidated, old .tmp and .log files directly in the current user's local temporary folder. Go back to change the selection before deleting.

## If a check fails

Open **About → Status report**. Review versions, appearance, WSL inventory, permission service, recovery and update status. Suggestions appear below the text. The snapshot stays fixed until you choose Refresh. Copy report only copies the text inside the frame. It omits names, folders, commands, messages and keys. Include the action and what happened separately if you share an issue. Keep .pulse files private. They can contain personal settings and command arguments.

## Limits and rollback

- Test coverage includes synthetic Windows and WSL snapshots, isolated configuration transfers and a local WebView2 run. Acceptance still includes Windows 11, physical displays, UAC, the actual sign-in path and service after reboot. The Windows shell experiment is separate. Linux and macOS are research builds.
- Administrative access is optional. A process may still be protected by Windows. There is no automatic permission transfer across different executables.
- A paused distribution follows the selected pause period. Choosing **Until manual start** keeps the hold until you start the distribution from Airkeep. Other software, including Docker Desktop, can independently start WSL. Inspect **Environments** before resuming automation.
- For rollback, finish trials, disable the optional bar and save a separate current backup. Version 1.12.4 cannot import a .pulse file. If you need the earlier settings, review the private copy and restore it in Airkeep before reinstalling 1.12.4. Exit the monitor. Reinstall the earlier package in the same location. If an Airkeep sign-in entry already exists, clear the login task in the older installer. Version 1.12.4 uses a different shortcut name and can add a second sign-in entry. Recheck permissions and startup. An older release may ignore new fields. A settings backup cannot recover deleted files.

[Compatibility matrix](airkeep-compatibility.md) · [Recovery guide](recovery.md) · [Test procedure](testing.md) · [Desktop experiment](desktop-lab.md)
