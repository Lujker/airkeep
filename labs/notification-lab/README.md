# Windows notification experiment

This folder contains an isolated test application. It is not a component of the WSL Pulse installer or portable ZIP. It never contacts the Pulse monitor or MCP. No reader is installed or activated when Pulse runs.

## Scope

The lab targets a clean, disposable Windows test account. Windows grants access to the whole notification center. A dedicated application package declares [userNotificationListener](https://learn.microsoft.com/en-us/uwp/schemas/appxpackage/uapmanifestschema/element-uap3-capability). Permission is requested only when a tester chooses **Request Windows access and start reading** while the test is open. If access has already been granted, this button starts a new session without requesting it again. Access to the other sources remains disabled in Pulse.

The [listener](https://learn.microsoft.com/en-us/windows/apps/develop/notifications/app-notifications/notification-listener) receives the system snapshot. It checks package identity before examining an item. Only this test package contributes message IDs, timestamps and counts in memory. The content check compares against a fixed test title. The application stores no notification data on disk. It has no network capability, external actions, arguments to run, background worker registration, screen capture, OS notification removal, forwarding or credential inputs.

The status view distinguishes manual refresh from change events. Change callbacks trigger reconciliation, so losing one callback does not prevent resync. Simultaneous requests coalesce. Up to 32 matching IDs with creation times can remain in one snapshot. Counts reflect the current sample and are not an exhaustive activity log. The test stops on hide and when loss of permission is observed. Windows controls permission separately from **Stop and clear the test**. Stop invalidates pending results and clears memory. Notifications already shown in Windows remain there.

## Reproduce the non-interactive checks

Run `labs\notification-lab\build-lab.cmd` from the working copy after `build.cmd qa`. It requires x64 Visual C++ with C++/WinRT and the Windows SDK. It compiles and runs a portable state test that uses synthetic ID pairs and no Windows notification API. It then compiles the AppContainer executable, packages only the executable, manifest and three project icon frames with [MakeAppx](https://learn.microsoft.com/en-us/windows/msix/package/create-app-package-with-makeappx-tool), and checks archive members and digests.

The result in `build/notification-lab` is **unsigned**. There is no signing key, certificate installation, package registration, reader launch or permission dialog in these commands. Never distribute the test package with a release. Any supervised OS trial requires a separate decision and suitable signing and test infrastructure.

## Pending trials on a disposable account

Use separate clean installations of Windows 10 and Windows 11. Keep the system panel available and the test package separate from WSL Pulse.

| Case | Required observation |
| --- | --- |
| Fresh account, inactive | The lab reports that reading is off. No session starts on launch. |
| Deny or dismiss | No snapshot and no automatic repeated prompt. Stopping while a prompt is open invalidates its reply. |
| Grant | Send one test banner. Check the exact title match and a creation timestamp. An unrelated test package must not contribute a row. |
| Center only | Use the [silent test sample](https://learn.microsoft.com/en-us/uwp/api/windows.ui.notifications.toastnotification.suppresspopup). Compare the notification center with a regular banner. Preserve all Windows settings. |
| Dismiss in Windows | Refresh. Check the missing count. The lab never dismisses a system notification itself. |
| Rapid updates | Trigger several samples. Verify no overlapping reads and compare the count with an explicit refresh. |
| Revoke, lock or hide | Record how soon access loss is observed. Check an in-flight reply cannot restore old data. No message text should remain in the UI. |
| Close and reopen | Check the reader stays off, even after a prior grant. Use the button to start a new session. |
| Measurements | Five pairs with and without the component. Record launch time, CPU, private and working memory, wakeups per minute, number and duration of reads in idle and during changes. |

The test does not attempt to activate another application's message, enumerate reply controls or replace its delivery. Distinguish software permissions from availability of banners and entries in the system notification center.
