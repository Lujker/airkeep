[WSL Pulse](../../README.md)  /  [Русский](access.ru.md)

# Permissions and privacy

## Administrator mode

Open **Settings → Permissions**. Pulse starts with normal permissions. Without the service the shield requests temporary access until you exit Pulse.

1. Choose which manual actions to allow. Permissions cover service control, service startup types, shared startup entries, eligible scheduled tasks and Windows power plans.
2. Select **Install and enable**. Review the list and confirm UAC using the same administrator account. The optional WSL Pulse Service starts automatically with Windows. The desktop app can start at sign-in independently via **Settings → General**.
3. Restarting Pulse or Windows restores access for the same account and executable without another UAC prompt. Confirm each actual change in a Windows dialog. The shield toggles persistent access. Turning it off leaves the service installed. Use **Remove** to uninstall it.

The service runs as LocalSystem from a protected folder under Program Files. It accepts a limited set of local requests from the authorized account and checks the executable SHA-256. It has no command or script execution interface. Reducing the selected permissions takes effect immediately. Granting additional rights beyond the original selection, changing the Pulse binary, or maintaining the service requires UAC. After a Pulse update, select **Update permissions and service** to authorize the new version. Portable users should remove the service before deleting the executable.

**System startup** filters the startup tree to Windows services and supported all-user Run entries. Use the status column to choose a service startup type. The original state remains visible until Windows confirms the change. To switch power plans, select an existing scheme under **Permissions**.

In **Services**, select a Windows service to request start or stop or change its startup type. Disabling startup leaves a running service running. Windows permissions, protected services and dependencies still apply. In **Startup apps**, supported machine Run and Run32 entries can be enabled or disabled for all users. Pulse leaves their commands intact. Unknown approval formats and personal overrides stay read-only. Confirm each elevated action separately. Scripts, sign-in rules, WSL and MCP keep their normal permissions.

## Connect an optional local agent

In **Settings → MCP**, start with **Summary only**. Copy **Show JSON** into your trusted client to use `WslPulse.exe --mcp` over stdio. The summary includes aggregate memory, profile options, rule types and startup order. A client may forward data to its provider. The configuration contains your local path. Keep it private.

**Summary and drafts** exposes the capability catalog and accepts one pending proposal. A local agent can propose a profile, a Windows notification rule, a component or a workflow. Review the differences in Pulse. Saving the reviewed draft consumes the proposal. Dismiss it to reject the changes. Stale proposals must be recreated against the latest revision. MCP starts disabled and is unavailable when elevated.

Read `pulse_summary` and check `capabilities` to learn the permitted node types, ports, triggers and [connection IDs](connections.md). Use `pulse_check_workflow` with the current revision and a unique request ID to validate a graph. Submit the same arguments with `pulse_propose_workflow` for local review. The board opens a disabled draft. Use zero-based indices for the entry and both outputs. Set `okTo` to -1 to end or omit `failTo` to stop on failure. Choose executable paths, scripts and arguments locally. This example proposes a network check after resume.

```json
{
  "name": "Network after resume",
  "revision": "<pulse_summary.revision>",
  "requestId": "review-01",
  "trigger": "resume",
  "startAt": 0,
  "steps": [
    {
      "kind": "wait",
      "name": "Network",
      "gate": "net",
      "timeout": 60,
      "okTo": 1,
      "failTo": 2
    },
    {
      "kind": "note",
      "name": "Online",
      "okTo": -1
    },
    {
      "kind": "note",
      "name": "Offline",
      "okTo": -1
    }
  ]
}
```

### Edit an existing workflow

Use `pulse_inspect_workflow` with the current revision and a zero-based rule index. The reply contains wiring, step references, timing, support status and a redacted trace. It excludes private titles, paths, arguments, selectors, field contents and message text. Honor `editable` and `support`. Existing local-only steps can be preserved without exposing their settings.

Use `pulse_check_revision` to preview a change and `pulse_revise_workflow` to submit it. For a nested branch add `path`, for example `[{"index":0,"branch":1}]`. Use `copyAs` to make an independent workflow. A batch of up to 32 edits can insert, replace, move, remove or change a step. Each edit uses indices after previous edits in that batch. Pass the step's `ref` to guard the target. Include the current revision on every proposal. Use a new request ID when submitting a different proposal.

```json
{
  "index": 0,
  "revision": "<pulse_summary.revision>",
  "requestId": "review-02",
  "edits": [{"op": "set", "node": 0, "timeout": 45}]
}
```

Set `trigger` to `login`, `daily`, `service`, `memory`, `app`, `resume`, `wsl` or `manual` and use the matching event fields from the tool schema. `canvasHost` and `folders` place the card. They never start it. The two check tools only forecast a route. Include optional sample inputs to check a different outcome.

Use `probe` with `sensor` and `out` to name a value. A `compare` node takes `arg`, `op` (gt, ge, lt, le, eq or ne), integer `value` and boolean output name `out`. A `branch` follows `okTo` for true and `failTo` for false. A group can use inline `parts` with `name`, `startAt` and `steps`, or eligible saved rule indices. See [Workflow canvas](automation.md) for limits.

### Request a real action

**Action requests** is a separate opt-in under **Settings → MCP**. With both permissions, `pulse_request_action` can ask to run an enabled manual workflow, cancel the matching agent-requested run or restore the last saved board. Use `action` of `run`, `cancel` or `restore`, a fresh revision and a new request ID. Include `index` only for run or cancel. Each request waits for the user's confirmation in Pulse. The tool cannot approve its own changes. Read the updated summary and trace to verify the outcome. Restoring a plan cannot reverse completed external actions.

### Diagnostics in the 1.13.1 preview

With **Summary only**, call `pulse_check_optimization` with no arguments to use the current settings. Optional fields are `threshold` (50–99%), `duration` (10–600 s) and `cooldown` (60–3600 s). The numeric report estimates episodes over the last 15 minutes. It omits process names and paths. Missing values use −1, `appCpu` uses hundredths of one percent and memory uses MiB. A missing monitor or stale reading returns `available: false`.

To use `pulse_propose_optimization`, enable **Summary and drafts** and **Action requests**. Supply the current `revision` from `pulse_summary`, `sampleToken` from the check, a fresh `requestId`, `action: "trial"`, `pace` (5 or 10 seconds, longer than the current interval) and `minutes` (5, 15, 30 or 60). Review and confirm in Pulse. Call the check again to see comparison results. To request an early return for an MCP-initiated trial, refresh both tokens and the request ID, send `action: "undoTrial"` without `pace` or `minutes` and confirm locally. Only the user can end a manually initiated trial.

[Read the forecast and comparison](diagnostics.md)

## Privacy and integration

The chart cache in %LOCALAPPDATA%\WSL Pulse\graph-cache-v1.dat contains timestamps and aggregate readings only, with no names or commands. The separate optional Optimizer history can include process names. The app sends no telemetry. The optional Tribute link opens a donation page in the browser. Every 30 seconds by default it queries `wsl.exe --list --quiet` and `wsl.exe --list --running --quiet`. These can contact the WSL service. These list queries run no commands inside distributions. A question mark means the query failed. A dash means a reading is unavailable.

**Profile** is optional. A trusted shortcut at `%LOCALAPPDATA%\WSL Pulse\Controller.lnk` opens on click. An explicitly enabled local profile can instead supply a separate controller. A migrated profile can run without the controller. A local profile can check a loopback HTTP response, the Linux ingress listener and the reverse connection separately. If a local network monitor supplies a fresh status, Pulse can also show LAN SSH, direct HTTP and HTTPS via a proxy. Stale results turn gray after 90 seconds. A failed endpoint check does not imply that the proxy service has stopped. No controller or service configuration ships in the release. Keep private settings and screenshots out of public reports.

<details><summary>Local controller interface</summary>

Use a trusted `%LOCALAPPDATA%\WSL Pulse\PulseControl.exe` and set the DWORD `LocalProfile` to 1 in the preferences key. Restart Pulse as a standard user. Opening Profile requests `status`. Profile actions request confirmation before passing exactly one argument, `on`, `eco`, `restart` or `off`. The controller defines their effects. It must handle its own permissions and timeouts and exit when complete.

Return UTF-16LE text on stdout with a summary line and up to 12 status lines prefixed by `+`, `-` or `?`. Prefix the summary with `!` for a diagnostic. Nonzero exit codes indicate failure. The monitor never invokes the controller during automatic sampling.

</details>
