[Airkeep](../../README.md)  /  [Русский](install.ru.md)

# Install and update

To migrate an existing installation, use Setup under the same Windows account. You can save a settings copy in the wizard. [Upgrade and rollback guide](preview.md).

## Get Airkeep

| Download for Windows x64 | When to use it |
| --- | --- |
| [**Download installer**](https://github.com/Lujker/airkeep/releases/latest/download/Airkeep-Setup-x64.exe) | Install for your account. Choose a desktop shortcut or start at sign-in. |
| [**Portable ZIP**](https://github.com/Lujker/airkeep/releases/latest/download/Airkeep-Portable-x64.zip) | Run the included executable. From 1.15.0 it is named `Airkeep.exe`. |
| [SHA-256 checksums](https://github.com/Lujker/airkeep/releases/latest/download/SHA256SUMS.txt) | Compare with `Get-FileHash .\Airkeep-Setup-x64.exe -Algorithm SHA256` in PowerShell. |
| [Offline demo](https://github.com/Lujker/airkeep/releases/latest/download/Airkeep-Demo.zip) | Extract the ZIP and open Airkeep-Try.html to explore the interface with sample data. |
| [Agent skill](https://github.com/Lujker/airkeep/releases/latest/download/Airkeep-MCP-skill.zip) | [Connect an MCP client and grant temporary access](discovery.md). |

The binaries are unsigned. Use the official releases linked above. Before a manual update or removal of the app, right-click the tray icon and choose **Exit monitor**. Uninstall the setup version from Windows Apps. For the portable version, remove the extracted folder.

The dashboard requires Microsoft Edge WebView2 Runtime. Monitoring works with standard user permissions. [Read the release notes](https://github.com/Lujker/airkeep/releases/tag/v1.15.0)

## Set up WSL and Docker

Open **WSL → Set up WSL & Docker**. Review the detected components. Install the WSL platform first, restart Windows if requested, then choose a distribution. Complete the first Linux launch to create your user. Docker Desktop is optional. Its installer uses WinGet and may ask you to finish setup in Docker Desktop.

- **First launch.** Choose **Overview → Widgets** to arrange the dashboard. Open **Automations → Editor** and select a distribution on the board to inspect its launch settings and services. Enable Keep running only where needed.

## Update Airkeep

Open **About → Airkeep updates**. Checks run manually by default. You can enable daily checks or automatic downloads from GitHub. Airkeep checks the version, size and SHA-256 before running the installer. Save any drafts before confirming. The monitor exits and opens the Windows wizard. If you cancel the wizard, start the monitor again. Portable users can extract the new ZIP instead.

- **Manual upgrade.** Exit the monitor from the tray and accept the folder suggested by Setup. Airkeep keeps your preferences and automations in your Windows profile. If you already installed the service, choose **Settings → Permissions → Update permissions and service** and confirm UAC for the new executable.
- **Shared PCs.** One optional service can be installed per machine. Persistent access belongs to the administrator account that installed it. Other users keep their own monitoring preferences. Supplying another account’s credentials at the UAC prompt does not grant persistent access.

Save shell work before closing Airkeep for an update. Updating Airkeep does not update WSL, Docker Desktop or Linux packages.

Setup shortcuts request the widget on first use. A portable launch without flags opens the dashboard.

| Launch option | Effect |
| --- | --- |
| `--tray` | Start with the dashboard hidden |
| `--widget` | Show the widget unless disabled in preferences |
| `--host` | Include WSL, VM, CPU and RAM for this launch |
