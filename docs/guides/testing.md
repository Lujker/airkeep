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
| `widget.exe --migration-test` | Uses a volatile registry branch. Checks legacy rules, holds, revisions, restore, permissions, local review and action requests. |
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
```

Use [Build and test](build.md) to create the installer and portable ZIP. The hosted runner's install and uninstall test belongs on a disposable Windows machine. Keep it separate from a user's installed copy.
