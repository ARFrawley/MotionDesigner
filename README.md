# MIDInfinity Motion 0.1 Genesis

Independent MIDI automation generator, first testable foundation. No neural network, audio analysis, audio hosting, or runtime network dependency. The native edition is designed as a silent VST3 instrument with an editor; it generates files, not audio, and does not emit live MIDI yet. The offline browser version is an independent equivalent editor. No changes to MIDInfinity or MIDInfinity Drums.

## Fast FL Studio test (no compilation required)

1. Open `web/MIDInfinity_Motion_0.1.html` locally in a desktop browser. Select an engine and generate. Paint to edit if desired. Export MIDI CC. Alternatively use `examples/Motion_Example_Rise.mid` (8 bars, 4/4, 128 BPM, CC1 on MIDI channel 1).
2. In a disposable FL Studio project, touch the destination control (e.g. Sylenth1 cutoff). For a native knob, right-click > Edit events; for a third-party plugin, use Tools > Last tweaked > Edit events or locate the parameter in Browser > Current project. Use a fresh empty pattern. The exact menu varies with wrapper/version.
3. In the Event Editor, use Ctrl+M (Import MIDI), select the generated file and select its CC number/channel in the import dialog if offered. Confirm the curve appears. Do not use the normal note import in Piano Roll.
4. In the Event Editor menu choose Edit > Turn into automation clip. Place the resulting clip at the intended Playlist bar and check the parameter responds. If there is no curve or the timing is wrong, report the exact menu/dialog and version. Project tempo may remain unchanged; the file has tempo metadata and quarter-note timing, but FL controls project tempo.
5. Optional: save a native automation clip via the channel menu's Save channel state as (FST). Direct drag of a MIDI file into the Playlist is not promised to import automation; use Event Editor if necessary.

Official documentation: https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/automation_eventeditor.htm ; https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/playlist_automationclip.htm

## Windows VST3 build (GitHub Actions)

1. Extract the source ZIP. Upload its contents to a **new repository** with `CMakeLists.txt`, `src`, `tests`, and `.github` at repository root. Ensure `.github/workflows/build.yml` actually appears on GitHub; hidden folders may be skipped by GUI upload. Use Add file > Create new file to recreate that path if needed, copying its contents from the source ZIP.
2. Open Actions > Build Motion Windows VST3 > Run workflow. A push to main/master also starts the workflow. The build obtains pinned JUCE 8.0.6 from GitHub, compiles x64 Release, runs core tests and uploads an artifact only on success.
3. Download `MIDInfinity-Motion-0.1-Windows-VST3` from the completed run. Unzip it. Copy the entire `MIDInfinity Motion.vst3` bundle (not just the inner binary) to `C:\Program Files\Common Files\VST3`. Rescan FL Studio Plugin Manager and open it as a generator. If compilation fails, share the build log. This package is source, not a compiled plugin.
4. In the plugin, change controls, paint, then use Save MIDI (file chooser). Drag MIDI initiates a Windows file drag of a saved MIDI file from Downloads; clicking it saves a file instead. Host drag/drop behavior is untested and is not equivalent to direct native automation clip creation. Use Event Editor transfer as described above.

Local native build (Visual Studio C++ workload, CMake, Git): `cmake -S . -B build -A x64`, `cmake --build build --config Release`, `ctest --test-dir build -C Release --output-on-failure`. To build with no network, supply a local licensed JUCE source tree in `JUCE/`. JUCE is dual-licensed; see https://juce.com/legal/ and comply with license obligations for distributing compiled binaries. No JUCE source is bundled here.

## Native automation clip investigation

No fabricated FST writer is included. `tools/inspect_fst.py` is a read-only sample comparator. Please supply five small FST samples from the same FL version and same automation clip channel, with a known 4-bar span, no parameter linked if feasible:

- A: flat at 0%; B: flat at 100%; C: linear 0→100%; D: same endpoints with changed tension; E: three points with a middle point at bar 3, 25%.
- Save each with **Save channel state as**, without changing unrelated settings or the channel name if possible. If unavailable, say so; we can investigate clipboard or FLP samples instead. Do not share an entire personal project unnecessarily.
- `python tools/inspect_fst.py A.fst B.fst C.fst D.fst E.fst` shows changed byte ranges. The comparator does not claim to decode or synthesize the native format. The next release should derive and test a verified exporter from actual samples; clipboard encoding is also not yet implemented.

## Engine and implementation ledger

16 deterministic engines: exponential rise/fall, sidechain pump, sine/triangle LFO, trance gate, accelerating LFO, rhythmic staircase, organic drift, pitch scoop (CC-shaped envelope, not pitch-bend messages), evolving vibrato, stereo swing, delay throws, tension/release, polyrhythm and morphing LFO. Target CC is chosen by the user; engine names describe shape, not automatic plugin mappings. One lane; 1–128 bars, 1–12 quarter-note beats/bar, depth, cycles, tension, seed, variation and inversion; no audio. Browser supports undo/redo, painting, JSON/CSV export/import (JSON only import) and selectable sample rate. Native supports painting, undo, file save/drag and plugin state serialization; fixed 48 samples/beat, no redo yet. Shape controls regenerate and can replace painted edits; undo restores them. Browser invert is nondestructive to existing curve shape; native invert regenerates. Export uses standard MIDI 1.0 CC (7-bit), 960 PPQ, explicit tempo and meter metadata. Consecutive equal CC values are suppressed, with endpoint preserved. Pitch bend, host tempo sync, 32 lanes, FST export, clipboard and mapping presets remain future features. No direct parameter connection or automatic Playlist placement yet.

## Verification / optimization

- C++17 standalone engine compiled with GCC and passed CTest: 16 distinct default MIDI outputs, deterministic seed results, numeric bounds, paint and 147,457-point maximum clip. A separate Python mido check validated native sample start/end values, 960 PPQ, 8-bar end tick, 128 BPM and 129 CC events (128 distinct values, plus a repeated endpoint), no notes. Default browser and C++ MIDI bytes matched exactly.
- Chromium browser tests used injected offline HTML (the sandbox blocks file:// navigation), 1100×800 and 390×844 viewports. Both passed engine distinctness, paint, undo/redo, actual MIDI download/parse and max length. Maximum-size ramp generation took ~12–14 ms and MIDI export ~3–4 ms in this environment; not a Windows/FL performance claim. iPhone Safari not tested.
- Runtime optimization: frame-coalesced canvas redraw, capped device pixel ratio, reuse backing store unless resized, display downsampling and binary-search native painting; no engine computation on the native audio callback.
- Resource optimization: typed browser curve buffers, bounded eight-step undo, reserved native vectors, deduplicated MIDI output; no measured before/after baseline since this is the first release. Native plugin wrapper is not compiled or host-tested here; no JUCE/Windows toolchain installed. GitHub workflow is supplied for the first compilation. FL Studio import and drag are not locally tested. Browser tests require Chromium, playwright and mido for developers only; runtime HTML needs none.
