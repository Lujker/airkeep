[WSL Pulse](../../README.md) / [Русский](recovery.ru.md)

# Moving and recovering settings

Open **Settings → General → Backup and transfer** from a regular Windows session. Both kinds of copies use a new file on a fixed local drive. Pulse reads it back and verifies it after saving.

| Purpose | Format | Contents |
| --- | --- | --- |
| Take a layout to a second PC | JSON | Tab order, supported widget layout, list and chart display preferences, compact layout, refresh preferences and the choice to remember your place. |
| Restore a local configuration | .pulse | Layout, local view preferences, taskbar settings, language, profiles, board, rules, Pulse queue, Pulse startup apps and eligible WSL startup plans. Protected under the current Windows account. |

A private file can contain local paths, command arguments and workflow data. Keep it private. Files exclude the notification feed, stored connection credentials, agents' access keys, Windows sign-in credentials and permission grants. A copy does not back up Linux files, Windows services, WSL disks or the contents of a running terminal.

1. Save or cancel pending edits. Finish long operations and close terminal sessions before applying a backup.
2. Select **Import** for a layout or **Restore** for a private file. Review the changed sections. The review expires after two minutes.
3. Check the detailed local confirmation. A changed or reinstalled distribution, a newer configuration, missing application or a busy executor can block restoration. Review conflicts first. Existing manual stops remain in force.
4. To go back, select **Before last restore → Review**. The previous configuration stays in a separate encrypted local snapshot. If the app is interrupted mid-write, the next startup checks the recorded values before rolling back. Conflicting edits prevent automatic overwrite.

### After an interrupted import

Pulse checks each affected section at the next launch. If you changed the interface after the interruption, for instance, Pulse keeps the newer layout and rolls back the startup queue. Each distribution must still have its recorded registration ID.

Open **Backup and transfer** and check any sections with newer values. You can export the current state to a new private copy before continuing. If everything looks right, choose **Keep current settings** and confirm. Pulse clears the interrupted import record and enables restore again. The encrypted pre-import copy remains available until the next restore. You cannot dismiss an unresolved read or write failure this way.

## Navigation

- Press **Ctrl+K** outside text fields and terminal input. Search tabs, settings, distributions and already loaded services or processes. Select with arrows, Enter or the mouse. Escape closes the list.
- Drag a navigation icon or focus it and use **Alt+← / →**. Reset in **Settings → General**.
- Under **Overview → Widgets**, cycle small cards between one, two and all columns. Some cards always span the grid.
- **Resume where I left off** is optional. It remembers the last ordinary destination and positions locally. An explicitly requested tab takes precedence. Remembering a terminal tab never opens a shell automatically.
- The status bar shows ongoing transfers and other busy operations. Cancellation is available only in the supported download stage.

## Window recovery

A native inline retry button can appear if the dashboard stops responding. It disappears when the dashboard replies. Reloading can discard unsaved UI edits. A renderer exit triggers bounded retries. Recovery invalidates pending confirmations and reconnects surviving terminal sessions by their existing identifiers. It never replays input. Earlier terminal scrollback can be lost.
