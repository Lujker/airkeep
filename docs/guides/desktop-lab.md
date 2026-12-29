[Airkeep](../../README.md) / [1.14 preview](preview.md) / [Русский](desktop-lab.ru.md)

# Airkeep Desktop lab

This interactive study runs as a single offline web page. All applications, notifications, automation nodes, device controls and Windows surfaces in it are simulations. The 1.14 installer does not change the Start menu or install a Desktop companion.

![The sample desktop and Activity preview](../desktop-lab.png)

## Preview decision

Turn on the optional three-group bar in **Settings → Taskbar → Show the bar**. Choose a display, edge and size. Drag groups on the sample or press Alt with Left, Right, Home or End. Switch between up to three recent windows. Hover over the center to preview activity. Click to keep the inbox open for replies. Select WSL to see distributions or CPU or memory to open a detailed chart. An optional Ctrl + Alt + B shortcut focuses the bar. Navigate with Tab or arrows, Ctrl + Left / Right between groups, Enter to activate and Escape to return. You can also turn it off from the tray.

The row floats over windows inside the work area. It hides on lock and in full screen. Disconnecting a display falls back to the primary. Some windows have only fallback icons. Windows can decline a focus change.

Keep the standard Windows taskbar and tray. Start and full replacement stay in the lab until Explorer recovery, screen readers, virtual desktops, protected windows, auto-hide and mixed DPI have been verified on physical Windows 10 and 11 systems.


## Open the lab

From a local copy of the project, run `node tools/desktop-lab.js`. Open `build/desktop-lab/Airkeep-Desktop.html` in a browser. The Russian file ends in `-RU.html`. Neither file requires the Airkeep app, a server or a network connection. Changes live only in that tab. Use sample text only. **F1** shows the guided routes and **Esc** dismisses a menu or switches the simulated taskbar back to Windows. Close the page to end the session.

| Try this | What to look for |
| --- | --- |
| Select Islands, Classic or Minimal at the top. | The taskbar groups change. The work in the main window stays in place. |
| Scroll over the center or focus its tile and press Up or Down. The open preview also has arrows. | Browse questions, WSL alerts and progress without marking them read. Deferred items stay out of the rotation. Closing restores the priority item. Private mode disables browsing. |
| Click the question in the center, type a reply and press F2 and F3 before sending. | New incidents and progress do not change the recipient or erase your draft. Open Activity to review the same event. |
| Open the memory incident. | Try the 30-second change, compare, undo and open an **inactive** workflow draft. Failure simulation never changes real settings. |
| Try **Ctrl+K** and search for `@ Debian`, `# nginx` or `8080`. | Selecting a stopped distribution leaves it stopped. **Alt+Left** returns to the previous view. |
| Select a process, minimize Airkeep and select its icon. | The row and scroll position survive the switch. Try the context menu using **Shift+F10**. |
| Press **Alt+6** and select two editable nodes with Ctrl+click. | **Ctrl+G** groups them. Open the group, edit a connection or add a step. Revert cancels the draft. |
| Press **Alt+8** and customize the panel. | Reorder modules, compare displays, set a layout per context and enable automatic changes for the simulation. Manual choices take priority. |
| In **F1**, select **Test recovery**. | Try a hang, display loss or shell interruption. The simulated main window stays available. A late reply cannot reopen a stopped panel. |

The study draws original controls with visual inspiration from [Smooth](https://github.com/fursonek/smooth). No external themes, binary components or Windows hooks are loaded.

## Limits

Display scaling and failure handling have automated checks in a browser and with isolated test data. Virtual desktops, elevated targets, Windows 11 hardware, Explorer restarts, real third-party tray access and mixed-DPI displays still require native verification. The page cannot capture a Windows key or suppress a system menu. The system taskbar is always available. The [notification center inside Airkeep](windows-notifications.md) has its own controls and permissions.

For reproducible local tests, see [Testing](testing.md).
