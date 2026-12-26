[WSL Pulse](../../README.md) / [Русский](preview.ru.md)

# Try the 1.13 preview

The download buttons on the main page still point to the stable release. A preview package includes the same executable in the installer and portable ZIP. Both use the current Windows profile. Use a separate Windows test account if you need to keep an existing profile untouched.

## Before changing a working installation

1. Save terminal sessions and take a backup of your current settings and your distributions. Retain the previous installer and compare the preview's SHA-256 with the manifest for that exact package.
2. Exit the Pulse monitor from the tray. Closing the monitor doesn't require shutting down running distributions. Run the new installer under the same Windows account.
3. If you already use the optional service, open **Settings → Permissions** and check its status. An executable change may require **Update permissions and service** and a UAC confirmation. These rights are optional.
4. Check language, taskbar widgets, disabled workflows and manually stopped distributions before testing changes. A portable launch also reads existing settings and can run saved workflows. [Read about local backups and rollback](recovery.md).

## Six things to try

| Goal | Start here | What to check |
| --- | --- | --- |
| Find a busy app | **Resources** or **Ctrl+K** | Inspect a process, pin it and compare two snapshots. A reused process ID must not inherit the previous selection. Some elevated or protected targets have restricted details. |
| Understand a spike | **Optimizer → History** | Move the cursor across linked plots and select an event to see the associated observation. Gaps mean readings were unavailable. Recording and clearing are separate operations. |
| Compare the cost of monitoring | **Optimizer → Diagnostics → Pulse** | Look at CPU and private memory by component. Try a slower refresh rate while doing the same work. Faster sampling can cost more CPU. [Reading the measurements](diagnostics.md). |
| Investigate Linux memory | **WSL → Summary** | Check guest file cache and available memory. Multiple distributions can share the same VM. Never add guest RSS to that VM's Windows memory reading. Opening a stopped guest's page preserves its manual stop. |
| Test a recommendation | **Optimizer → Automations** | Open the proposed disabled draft and inspect the trigger, branches, delay and reset. Simulate it before applying. Shared templates require local bindings. [Automation guide](automation.md). |
| Review a failure | **Alt+N**, the bell or tray | Filter by source, pin an incident, open its history and inspect recovery. Configure quiet hours before enabling optional delivery. [Notification settings](windows-notifications.md). |

![PC diagnostics with example readings](../diagnostics-preview.png)

Temporary tests affect the chosen target. Use an expendable process for a priority trial. Compare similar periods and workloads, then verify the rollback. A reduced number in a demo is never a guarantee of savings.

## Search the current snapshots

Press **Ctrl+K** and choose a filter or type it. Try `> build` for a workflow, `@ Ubuntu` for a distribution, `# memory` for a chart or `/ node` for a process. Queries like `service nginx` and `port 8080` use the loaded service lists and listening WSL sockets. Agent questions live in the notification center. The search index excludes message bodies, commands and full paths.

Visit a section first if its data is missing. Typing never polls the system. If Windows reuses a PID or a workflow changes, repeat your search. Selecting a workflow opens it for inspection. Running it takes a separate action.

## Agents and privacy

Incoming messages use their own [MCP client and permissions](agent-notifications.md). A reply is text. It cannot grant an agent permission to run an action. Access to the automation graph, [outbound channels and browser sessions](connections.md) is configured separately. The preview does not read other apps' Windows notifications.

## Separate Desktop lab

The [interactive mock-up](desktop-lab.md) runs offline on synthetic data. It is separate from the preview installer. The main Pulse window and the Windows taskbar stay in place.
