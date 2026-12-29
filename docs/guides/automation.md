[Airkeep](../../README.md)  /  [Русский](automation.ru.md)

# Startup and automation

**Automations → Editor** opens one board with Windows, the Airkeep queue, saved workflows and a card for every registered distribution. The pinned Windows shortcuts open **Services** and **Startup**. Viewing the board does not enable automatic launches.

[![Sample board with a 15-second delay before Ubuntu starts](../airkeep-board-light.png)](../airkeep-board-light.png)

**Windows startup approval.** The Airkeep queue depends on the sign-in shortcut. If Windows has disabled it, the old and new shortcuts conflict, or Windows cannot confirm approval, check the entry in **Startup** before changing the queue. Airkeep leaves the Windows decision intact. A disabled shortcut must be enabled separately if you want automatic sign-in launches.

## Try a manual workflow

1. Add a **Group**, enable **Workflow mode** and choose a manual trigger. An ordinary group keeps steps together without adding a trigger.
2. Press **A** and drag a delay and a notification into the group. Connect the right port of the delay to the left port of the notification. Select the line to edit its condition or delay. A reference link alone never starts a step.
3. Choose **Simulate** to check the route without running commands or sending messages. **Apply** saves board changes. **Revert** discards pending edits. Apply changes before quitting Airkeep. Changes to system settings may require separate confirmation.
4. Choose **Run** on the saved manual workflow for a real execution. Look for its result in **Activity log**.

The preview has 48 library entries. **HTTP**, **Notification channel**, **Browser** and **Windows app** use [locally approved connections](connections.md). Unconfigured steps cannot run. Docker and file-operation mockups, simultaneous start links and complex AND/OR joins still require **Simulation only**. Existing rules retain their original format until edited.

Ctrl-click or Shift-drag to select several blocks. Ctrl+G groups steps on the same level. Ctrl+Shift+G dissolves an ordinary group. Ctrl+D duplicates, Delete removes, Ctrl+Z undoes and Ctrl+Y redoes.

## Navigate a large board

Use **Events** to see early Windows services, boot tasks, sign-in order, distribution policies and independent triggers. Each row focuses its card. The map shows where the camera is. **F** focuses a selection and **Esc** returns. Toggle reference lines to reduce clutter. Arrange one level at a time and use Ctrl+Z to undo the arrangement.

A distribution can be a visual home for a manual workflow. Moving the card or choosing a context leaves its trigger unchanged. Choose the trigger explicitly to switch to automatic execution. Check the warning before applying. A manually stopped guest stays on hold until you resume it.

## Edit, test and restore

1. In a workflow, use **Actions and conditions** or the library to insert a **Subgraph**. **From a saved workflow** inserts a private copy of its actions. The copy gets new step IDs. The destination workflow controls when they run, even if the source was disabled.
2. Select **Edit on canvas** to change a branch. **Keep edits** returns to the parent draft. **Discard edits** drops just this visit. Only the outer **Apply** writes the plan. Each graph has up to 20 steps and nesting is limited to four levels.
3. For two to four independent checks, use **Parallel branches**. **Repeat** supports up to ten passes. These branches accept checks, waits, local messages and log entries. Use a subgraph for application launches or connected actions.
4. **Test route** takes sample CPU, memory, free memory and network state. Inject failure, timeout or cancellation at a step. This checks possible paths without starting a guest, opening an application or sending a request. Timing and sample results are estimates. A live manual run can pause before a step, including steps in a subgraph. Parallel branches and repeats run as one step for breakpoints.
5. Read the last run to inspect timing, skips and the path taken. Replaying a trace performs no actions. After saving, the curved arrow by **Revert** can restore the previous saved board when there are no pending edits. Airkeep checks the revision and the identity of each changed distribution first. A conflict leaves the current configuration intact.

A restore changes saved configuration. It cannot undo an action that has already run, recall a message or recreate a removed connection. Windows startup settings and the privileged service remain separate. The restore point belongs to the current Windows user.

## Dry-run debugger

**Simulate** on the toolbar animates links. To test a compiled route, select a workflow and open **Dry-run debugger** in its properties. Choose a preset or enter resource readings. **Sensor values** can supply a simulated file, service or process state. Select Unavailable to model a missing reading. The report flags assumptions about missing sensor or gate inputs.

1. Select **Preview route**. The workflow expands on the canvas. Check the current step, its next branch, model time and masked values in the inspector.
2. Choose Failure, Timeout or Cancel. Enter a step number or copy the path from the trace without the # sign. In a parallel step, `3/2/1` means the first step of branch 2 inside step 3. In a repeat, the middle number is the pass.
3. Step with F10, Shift+F10 or the arrows. Select the dot on a row and play to that breakpoint. These marks apply only to this preview. Editing any input resets it.
4. Try an inclusive **Within range** comparison or its complement **Outside range** at both bounds. Board checks under **Events** flag overlapping schedules, repeated targets and unavailable connections.

No delivery, command execution or reading of selected files occurs. Model time excludes live network latency. Parallel branches share their start time. The trace is capped at 256 entries. MCP dry runs accept `sample.inputs` keyed by probe output (including null for missing), `portReady` and a one-based `targetPath` instead of the zero-based `target`. Variable snapshots stay in the local inspector.

If the renderer restarts while the monitor is running, a banner offers to recover your working copy. A copy of the main graph stays in RAM after about 0.7 seconds of inactivity. Finish editing a nested group to include it. Agent proposals, oversized drafts and drafts for a different configuration are excluded. After a full exit only applied version history is available.

## Sign-in order

1. Select a workflow group on the board. Choose the Windows sign-in trigger, connect its actions and check the route. Enable the workflow and make sure Airkeep starts at sign-in.
2. Select **Airkeep queue**. Drag items under **At Windows sign-in** in the properties panel and choose **Apply**. The queue takes one position. Reorder its steps separately under **Queue steps**.
3. At the next sign-in, Airkeep skips disabled workflows. New workflows follow the queue by default. Add a readiness condition when you need to wait for an application. If WSL takes more than 15 seconds to initialize, available Windows workflows can run ahead of the queue.

Windows startup items, distribution policies and workflows triggered by other events run independently.

## Distribution startup

In **Automations → Editor**, select the distribution on the board. Set the sign-in delay and recovery policy in its properties. Airkeep stores separate policies per Windows user.

Expand the card to inspect its units. Use **Services and timers** in the properties panel to change the order. Review the required units and choose **Apply**.

- **Start at sign-in** starts the distribution after a delay of 0–300 seconds. A distribution can exit again without a workload.
- **Keep running** holds a private input pipe open to `/bin/cat`. Recovery can restart an unexpected stop. Stopping a distribution closes all its sessions and can lose unsaved work.
- **Services and timers** supports 32 entries. Drag to reorder them. An existing restriction may skip optional units. System units run as Linux root. With keep-alive, Airkeep checks these services about every 45 seconds. Repeated failures back off.
- **Before Windows sign-in** creates an independent Task Scheduler boot task for this account, with administrator approval. It runs the system WSL client and `/bin/sleep infinity` at limited privilege using S4U. Windows account policy, WSL availability before sign-in and the Linux image can affect startup. Test on your machine. Recovery and Airkeep service checks begin when Airkeep runs. **Remove the boot task here before uninstalling.** It survives removing Airkeep. Deleting the task does not terminate Linux.
- Linked profiles retain their external tasks. Check for conflicts before changing startup settings.

**Automatic sign-in** is optional and separate. After confirmation Airkeep downloads [Microsoft Sysinternals Autologon](https://learn.microsoft.com/en-us/sysinternals/downloads/autologon), verifies its signature, publisher and product, then opens it. Check the account, enter the Windows password in Microsoft's dialog and select **Enable**. Use **Disable** to revert. Airkeep never receives the password. Anyone at the PC can access the session and administrators can recover the stored credential. Avoid this on shared devices.

**Settings** includes compact previews, hover delay, full-screen visibility, WSL polling, drag-and-drop layout and quick actions.

**Startup apps** groups Windows and each registered distribution in one tree. Expand applications, tasks, services, timers and scripts. Search across branches or filter by source and state. A lock marks read-only entries regardless of their startup state. User switches change the Windows sign-in approval, leaving the command and arguments intact. Unknown approval formats remain read-only. The plus button adds a user Run entry or shortcut. The application group also lets you choose a local executable for Airkeep with up to 3,600 seconds of delay. Restore transferred items before removing Airkeep.

Select **Airkeep queue** on the board. Drag items in **Queue steps** or change the links for connected steps. Review delays, readiness conditions, timeouts and failure actions. Choose **Apply** to save. **Run queue** executes real actions. Arguments are stored in the Windows profile. Keep secrets out of them.

Use the distribution branch in **Startup apps** to manage systemd units in running distributions. Transfer is limited to eligible user services and timers. Ensure the distro starts before those steps. The optional Linux script editor needs Python 3 and owns one tagged user cron entry and one tagged boot command per distribution. A boot script must be a root-owned .sh file under /usr/local/sbin. An existing unrelated boot command is protected.

## Existing startup restrictions

If a previous installation had bindings, open **Settings → Earlier automations**. Check which future applications or optional services each restriction skips. A saved startup order, a running process and a manual distribution stop are independent.

- You can pause and restore a previous trigger, shortcut set, active restriction or automatic memory policy. These actions apply to later launches. They do not replay missed ones.
- To turn a supported trigger into a board rule, disable the original trigger first. Review the **disabled** draft. A suggested timed action lasts 15 minutes. It may differ from a previous all-day or while-open setting. Check the duration and effect before enabling the rule.
- Existing workflow references retain their saved behavior. If the change does not suit you, discard the draft or disable the new rule, then restore the earlier binding. The separate profile editor is retired.

![Inspecting a startup connection](../airkeep-board-dark.png)

## Templates and scripts

Press **A** on the board and expand **Templates and scripts**. Choose a template, review its targets, arguments and distributions, then simulate the route. Check the execution mode before enabling a workflow. Daily schedules use local time and require Airkeep to be running.

### Data and notifications

Simulation previews messages without sending Windows notifications.

Add **Notification** to a workflow or queue. During a real run, Airkeep logs the text in **Activity log** and requests a standard or silent Windows notification or a tray balloon. Windows may suppress banners. If integration is unavailable, standard messages use the tray and silent messages stay in history. If Windows disables notifications, Airkeep respects that setting. Simulation only previews the message. **Journal** records text only. Keep secrets out of both. With value insertion enabled, `CPU · {load}%` uses the output named `load` from the current run. Missing values appear as `?`. Commands and arguments never expand these tokens.

Choose a trigger, enable the workflow and apply the changes. Check the **Activity log** after a real run.

## Outgoing channels

Under **Settings → Connections**, add a channel, review the destination and save. Use **Check locally** first. Airkeep assembles a fixed test message, checks the address and shows field names and the acceptance rule. No request leaves the computer. This cannot verify the recipient or credentials.

| Destination | Setup | Confirmation |
| --- | --- | --- |
| Telegram | Bot token and chat ID | Successful HTTP response with `ok` set to true |
| Discord | Full incoming webhook URL for a regular text channel without extra parameters | HTTP 200 and a message ID |
| Webhook | HTTPS endpoint or loopback address, optional authentication and optional custom header | HTTP 2xx |

**Send test** asks separately before sending a real message. For HTTP connections, only GET and HEAD have a live test. With a generic webhook use **JSON format** to change the default `text` and `severity` fields. Clear the latter for a single text property. Setting the first field to `message` produces `{"message":"Airkeep · Test"}`. Keep secrets in the connection. In the graph select a channel, enter a plain message and optionally include approved numeric or yes/no variables. Avoid personal information in labels and templates.

Airkeep asks [Discord for confirmation](https://docs.discord.com/developers/resources/webhook) and disables parsed mentions for that destination. Silent delivery uses the [notification suppression flag](https://docs.discord.com/developers/resources/message). For several destinations, check each result. A timeout can leave delivery uncertain. Writes are never automatically retried. After acknowledgment Airkeep suppresses repeated identical messages to that connection for 30 seconds.


## Inspect and control a service

Choose **Services** and a running distribution with systemd. Airkeep combines the system and user managers' loaded units and installed definitions. Right-click a unit for actions. Check the list for PID, task count, memory and cumulative CPU time when available. Pin it for the taskbar preview. Starting, stopping or restarting a unit leaves systemd startup policy unchanged. Templates and names that need escaping are unsupported.

In **Automations → Editor**, choose Windows or a distribution. Select a service to monitor or start, or choose an executable for an app trigger or launch action. Windows service rules run without elevation. A stopped service trigger requires an observed running-to-stopped transition.
