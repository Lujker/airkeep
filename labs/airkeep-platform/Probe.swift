// Source experiment for a Mac. No helper, login item, network or elevation.
// Run only from a logged-in desktop if --appearance is requested.
import Foundation
import AppKit

struct Reading: Encodable {
    let schema = 1
    let platform = "macos"
    let logical: Int
    let memoryTotal: UInt64
    let diskAvailable: UInt64?
    let theme: String
    let reducedMotion: Bool?
    let reducedTransparency: Bool?
    let sample: Int
    let elapsedMs: Int
    // CPU utilization, available memory and GPU need separately verified providers.
    // Missing values must stay absent rather than being reported as zero.
}

let args = Array(CommandLine.arguments.dropFirst())
guard args.isEmpty || args == ["--appearance"] else {
    FileHandle.standardError.write(Data("Use --appearance or no arguments.\n".utf8))
    exit(2)
}
let process = ProcessInfo.processInfo
let startTime = process.systemUptime
let format = JSONEncoder()
format.outputFormatting = [.sortedKeys]
var style = "unknown"
var motion: Bool?
var transparency: Bool?
if args.contains("--appearance") {
    let app = NSApplication.shared
    _ = app.setActivationPolicy(.prohibited)
    if let match = app.effectiveAppearance.bestMatch(from: [.aqua, .darkAqua]) {
        style = match == .darkAqua ? "dark" : "light"
    }
    motion = NSWorkspace.shared.accessibilityDisplayShouldReduceMotion
    transparency = NSWorkspace.shared.accessibilityDisplayShouldReduceTransparency
}
for index in 0..<4 {
    if index > 0 { Thread.sleep(forTimeInterval: 1) }
    let disk = try? FileManager.default.attributesOfFileSystem(forPath: NSHomeDirectory())
    let available = (disk?[.systemFreeSize] as? NSNumber)?.uint64Value
    let row = Reading(logical: process.activeProcessorCount,
                      memoryTotal: process.physicalMemory,
                      diskAvailable: available,
                      theme: style,
                      reducedMotion: motion,
                      reducedTransparency: transparency,
                      sample: index,
                      elapsedMs: Int((process.systemUptime - startTime) * 1000))
    let line = try format.encode(row)
    FileHandle.standardOutput.write(line + Data([10]))
}
