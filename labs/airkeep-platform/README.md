# Airkeep platform probes

These experiments are outside the Windows installer. They make no application changes and create no login items. A host should render only supported capabilities. A missing measurement is unavailable, never zero. Only the system monitor, timeline, inbox, board model and theme preferences are plausible shared surfaces. Process handles, elevation, startup, menus, launch agents, notifications and updates need separate implementations and permissions.

| Capability | Windows preview | Linux experiment | macOS experiment |
| --- | --- | --- | --- |
| Sampling | Win32, PDH, DXGI, per-process identity | CPU deltas, available memory, visible cgroup ceiling and root disk space | Source for total memory, active logical CPUs and home volume free space |
| Theme | Application theme, light and dark plus native window updates | Optional portal request with an unknown fallback | Optional AppKit appearance and accessibility flags |
| Permissions | Standard user with an explicit optional helper | Ordinary UID only. No management or system bus | No management or authorization prompts |
| Packaging | Windows x64 setup and portable package | Short-lived Python zipapp tested in a Linux guest | Swift source. No signed application or helper |
| Background | Tray, optional bar and boot history | A detached test session, two finite readings, no desktop bus | Needs a real signed app and a test user |
| Environments | WSL and optional Docker Desktop | WSL is not offered as a host control. Local services and containers require separate adapters | WSL is not offered as a host control. Container support requires separate adapters |

## Linux

Run `python3 -IB tests/air-platform.py` from the checkout with Python 3.10+ as an ordinary user. It creates a temporary archive, runs it in two separate processes and discards the fixture. The second runs with a separate session, closed stdin and no display credentials. To read four samples directly, use `python3 -IB labs/airkeep-platform/linux --samples 4 --appearance`.

The first comparison needs two valid [kernel readings](https://docs.kernel.org/filesystems/proc.html). The implementation totals the first eight fields of the aggregate CPU row, skips guest double-counting, counts idle and I/O wait as inactive and skips intervals with decreasing counters. Available memory and visible [cgroup v2 limits](https://docs.kernel.org/admin-guide/cgroup-v2.html) are distinct. A namespace may hide tighter limits. Disk space uses [available blocks for the caller](https://docs.python.org/3/library/os.html#os.statvfs). On WSL all these counters describe the guest.

The optional [desktop portal query](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.Settings.html) uses the name of an already running session service and bounded calls. A missing session does not start one. In the Ubuntu guest the test returned four readings in about 3.26 seconds, an unknown color preference and a second successful run in a separate session. The first run's sampling loop used about 3.5 ms of process CPU in that interval. This excludes interpreter startup, appearance discovery and child CPU. It is not a desktop benchmark. Test GNOME and KDE, Wayland and X11, desktop changes, session locking, restart, permission denial, limited procfs and package removal before enabling any integration.

## macOS

The source has **not** been built or run on a Mac. On a disposable Mac with the Command Line Tools, build the read-only sample with `swiftc labs/airkeep-platform/Probe.swift -o build/AirkeepProbe` after creating the build directory. Run it without arguments for headless collection. Use `--appearance` only from a logged-in desktop. Compare with System Information, Activity Monitor and the home volume. The probe reads [physical memory](https://developer.apple.com/documentation/foundation/processinfo/physicalmemory), [application appearance](https://developer.apple.com/documentation/appkit/nsapplication/effectiveappearance) and [reduced motion](https://developer.apple.com/documentation/appkit/nsworkspace/accessibilitydisplayshouldreducemotion). CPU utilization, available memory, GPU, session recovery and any process actions remain unverified. Run signed packaging tests, [notarization](https://developer.apple.com/documentation/security/notarizing_macos_software_before_distribution), denied access and [explicit login-item registration](https://developer.apple.com/documentation/servicemanagement/smappservice) on Apple silicon before committing to distribution.

## Third-party components

Run `node tests/air-library.js`. This is a local policy exercise with a single declarative disk-space watch. The lab accepts test inputs from a simulated trusted metadata client. It cannot verify a publisher. There is no catalog URL, installer, script runner, downloader, registration or run action. The only possible output after approval is a disabled draft.

* A shipping client would need a maintained signed-metadata implementation with an independently trusted root, narrowly delegated publisher namespaces, length and digest binding, expiration, version checks, key rotation and rollback protection. See [The Update Framework specification](https://theupdateframework.github.io/specification/latest/). A digest alone establishes no publisher identity.
* Verify before download and again before each import. Bind local approval to the exact publisher, component and bytes. A new revision needs a fresh review. Display the source, requested capabilities, changes and local owner of each action. No imported component grants admin or MCP rights.
* Unavailable, expired, changed, revoked or unverified metadata must block imports. For installed items, retain the last verified origin and show a review item for matching revocations. Pause linked automated uses pending review, retain user edits and audit affected references. Offline clients cannot learn a new revocation until they reconnect. No remote deletion or replacement.
* Keep arbitrary code, third-party installers and external signing infrastructure out of scope. An opt-in library of reviewed data-only templates is a smaller first experiment. Existing rules remain local.

## Cost and exit criteria

These are rough engineering estimates for one developer with hardware access. They include tests and prototype packaging. They exclude stores, support, localization review, additional privileged features and long-term maintenance.

| Next experiment | Estimate | Decision test |
| --- | --- | --- |
| Linux native monitoring and theme on two desktops | 8–14 working days | Comparable readings, stable session startup, scoped permissions and predictable removal on both desktops |
| macOS native monitoring and menu bar | 12–20 working days plus signing access | Signed test application, verified counters, denied permissions, login management, lock, resume and clean uninstall |
| Shared read-only shell and adapters | 15–25 working days after native probes | Match missing-data behavior, themes, accessibility and idle costs. Keep the current Windows implementation working throughout. |
| Reviewed data-only template gallery | 5–9 working days | No executable content or silent activation. Preview and revoke a locally linked draft. |
| Independently published catalog | 20–35 additional working days plus security review and operations | Prove rotation, compromised publisher removal, offline expiry, rollback prevention, metadata recovery and per-user consent with a maintained client. |

The lab makes no cross-platform release promise and adds no profile or operating-mode surface.
