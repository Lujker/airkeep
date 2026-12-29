[Airkeep](../../README.md) / [1.14 preview](preview.md) / [Русский](windows-notifications.ru.md)

# Airkeep inbox and Windows notifications

The bell, Alt+N and the tray menu open the same local inbox. Open the sliders to choose the sources, delivery mode and quiet hours. A message can stay in the feed when its banner is muted. Workflow steps explicitly set to log only still go to the log. Airkeep observes failures in existing samples and jobs. A service that fails and recovers between two observations can escape detection.

Airkeep groups repeated failures by source and target. The original time and repeat count appear on the count badge. A successful check marks the incident recovered. Click the chart to examine resource history at the last failure. Available detail depends on the history you enabled. The feed stores at most 160 local cards, including up to 20 pins, for 1, 7 or 30 days. Expiration also applies to pins. Airkeep encrypts its own feed for the current Windows user. Clearing it leaves delivery settings, workflow history and Windows notifications unchanged.

## Optional taskbar tile

Turn on the taskbar widget, then enable **Notification tile** under **Settings → Taskbar** or **Tiles**. The tile uses spare room after the metrics. If it cannot fit, use the tray or choose a global notification shortcut. A shortcut already in use is reported. The previous Airkeep icon and Windows taskbar stay in place.

Hover for a preview without marking messages read. Click to keep it open, search and reply. Right-click for quiet mode and delivery settings. Escape or another window closes the flyout. Reopening starts in the feed. Drafts may survive a brief close, but the temporary view is released after 20 seconds. Text can be hidden outside the dashboard. Switching on privacy retires any preview that displayed message text and clears its temporary replies. A session lock clears the preview. Screen sharing tools that Windows does not report as presentation mode can still capture visible text. Turn on text hiding before sharing.

## Notifications from other apps

The installed and portable editions ship **without** a Windows listener. There is no request for access to other apps, forwarding, background task or automatic change to Windows.

| Environment | Current behavior | Verification |
| --- | --- | --- |
| Windows 10, unpackaged desktop process | Airkeep events only | Local read-only probe found the listener API, no package identity and denied access. No messages queried. |
| Windows 10 or 11, Inno Setup or portable | Airkeep events only | Neither packaging recipe registers a listener capability. The exact installed/portable combinations still need separate OS tests. |
| Windows 10 or 11, dedicated signed component | Proposed opt-in | The isolated lab compiles and packages an unsigned AppContainer. Signing, registration, permission dialogs and live tests on both systems remain pending. |

Microsoft documents a [package manifest capability and explicit consent](https://learn.microsoft.com/en-us/windows/apps/develop/notifications/app-notifications/notification-listener). The consent is broad. Filtering by application happens **after** Windows grants access. A signed [package with external location](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/grant-identity-to-nonpackaged-apps) is one option to evaluate. Package identity by itself does not establish permission. A separate component would isolate this feature from the service, main feed and MCP.

A lab implementation should check the access state before each read, reconcile a fresh snapshot after gaps and revoke all in-memory data on denial or lock. Match by application identity, notification ID and creation time. Allow a generic icon and empty text when the visual binding is missing. Keep text hidden by default. Local read markers are session-only. Do not remove the Windows original, pass messages to an agent or follow links supplied in notification text. The [listener interface](https://learn.microsoft.com/en-us/uwp/api/windows.ui.notifications.management.usernotificationlistener) does not offer a general way to reply to or activate an arbitrary app's original button. Windows has [separate settings for banners and the system notification center](https://support.microsoft.com/en-gb/windows/experience/notifications-and-do-not-disturb-in-windows). The user controls them.

## Reproducing the lab

From a Visual Studio developer shell, build `tests/notification-access.cpp` as a C++20 console program. Run it in the target packaging context. It checks API support and access status without a permission dialog. Run `node tests/windows-notices.js` in the UI test environment to create `build/labs/Windows-notifications.html` and exercise a synthetic snapshot offline. This test never contacts Windows or saves message text.

The separate [notification experiment](../../labs/notification-lab/README.md) has a second fixture. Run `labs\notification-lab\build-lab.cmd` to exercise consent and snapshot handling on synthetic IDs and validate an unsigned package without installing or starting the reader. The package has one notification capability and no network or background extensions. The installer and portable ZIP do not include it.

Before offering the integration, test the packaged component with disposable notifications on Windows 10 and 11. Include first-run denial, revocation, dismissal, lock/unlock, missed events, duplicate IDs, missing text, disabled banners and restart. Compare CPU, private memory and wakeups with the component disabled. Synthetic reconciliation timings exclude the real listener, process startup and rendering. There is no listener process or recurring OS notification scan in this build.
