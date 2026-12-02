# ZandersPreDrop

[![Quality Gate Status](https://sonarcloud.io/api/project_badges/measure?project=tape-stop_pre-drop&metric=alert_status)](https://sonarcloud.io/summary/new_code?id=tape-stop_pre-drop)

A one-knob "build-up" effect plugin for DAWs (VST3 / AU / AAX / Standalone), built with
[JUCE](https://juce.com). Turn a steady loop into the tension before a drop with a
single macro: as **Amount** rises, the plugin cuts the low end, swells reverb, washes
the signal out with delay, and lifts a filtered-noise riser underneath, all together.

The user manual is [`docs/manual/index.html`](docs/manual/index.html): open it in a
browser. It covers installing, every control with its range and default, the riser,
the downlifter, linking tracks, presets and troubleshooting. When you change a
control or a default, update the manual in the same pull request.

```
Amount  0% ............................................. 100%
HPF     |===================================================|  cut low end
Reverb  |===================================================|  swell space
Delay   |===================================================|  washed tail
Riser   |===================================================|  noise sweep
```

Every effect starts with the first percent of Amount and reaches its full level at
100%, on the same curve, so they rise in step. Reverb, delay and riser are calibrated
to the same level relative to your signal (-6 dB at full Amount with the effect
knobs at their 50% default), and the riser follows your track's loudness, so the
balance holds on quiet and loud material alike.

The riser can be your own sample: open **EFFECTS** and click the pill under the
**RISER** knob (it says *NOISE*), or drop a WAV / AIFF / FLAC anywhere on the plugin.
It plays at the same calibrated level as the built-in noise. The file (up to 60 s)
is saved inside the plugin state, so your Ableton project keeps its riser even if
the original file moves.

### Riser timing

That pill opens the **RISER** view: your sample's waveform with its bars (numbered)
and beats drawn over it, a playhead while it plays, and its timing:

- **BPM** is the sample's own tempo, which places its bars and beats. Drag it up or
  down, scroll, or double-click to type. A first guess comes from the file name
  ("128 BPM", "8 Bars") or, failing that, its length.
- **Drag the waveform** to stretch it against the bars: the point you grab lands where
  you let go (snapping to beat lines; hold shift to place it freely), which sets the
  BPM. The loop keeps its bars, so dragging the end of the sound onto a bar line
  cuts the quiet tail after it.
- **BARS** (with MATCH PROJECT) is how many bars loop: past them is cut, short of
  them is silence. Drag the amber loop-end line on the waveform to set it there too.
  By default it's the whole bars nearest the sample's length.
- **Meter**: 2/4, 3/4, 4/4, 5/4, 6/8, 7/8 or 12/8.
- **MATCH PROJECT** (on for a new sample): the riser plays at your project's tempo.
  When a build-up starts it waits for the next bar line (or starts at once if you're
  within a sixteenth past one) and loops its BARS; anything past them is shaded
  and doesn't play.
  Off, it plays the whole sample at its own speed, looping with a short crossfade.
- **KEEP PITCH** (with MATCH PROJECT): on, the sample is time-stretched to the
  project's tempo and keeps its pitch (re-rendered in the background when the tempo
  changes, straight away when bouncing); off, it plays faster or slower, like tape.

The timing is saved with the sample. Sets saved before riser timing existed keep
playing their riser at its own speed until you turn MATCH PROJECT on.

## Shaping the built-in effects

Open **EFFECTS** and click the pill under a knob to open that effect's view (BACK
returns to EFFECTS):

- **REVERB**: **SIZE** (the room at full Amount; it grows towards it), **DAMPING**,
  **WIDTH** and **PRE-DELAY** (up to 250 ms before the tail starts).
- **DELAY**: **TIME**, a note value at the project's tempo (1/32 to 1/1, with
  triplets and dotted notes) or, with **SYNC** off, milliseconds; **FEEDBACK** (at
  full Amount; it grows towards it); **TONE**, a low-pass on the repeats (OPEN leaves
  them as they are); and **PING-PONG**, echoes bouncing left and right.
- **HIGH-PASS**: **24 dB SLOPE** (off: 12 dB per octave) and **RESONANCE**, a peak at
  the cutoff. Its pill in EFFECTS shows the slope.
- **RISER** (with the built-in noise): where its sweep **START**s and **END**s, and its
  **RESONANCE** (wide noise to a whistle).

The defaults are PreDrop's original sound. Every setting is a parameter, so it's
saved with your set and can be automated, and each one keeps its effect at the
calibrated level (changing the tone or the resonance doesn't make it jump out). Linked
TRACKs and RETURNs use the main's settings. While one of your VST3 plug-ins plays the
reverb or delay its view dims these (the plug-in's own window has its settings); its
source pill sits at the top of the view.

## The downlifter: after the drop

A build-up needs somewhere to land. When Amount **drops**, falling from 50% or more to
10% or less within a beat (the way your automation falls at the drop), PreDrop plays a
downlifter over it instead of cutting the build-up off:

- the riser's noise turns around, sweeping down from where the build-up left it and
  fading out;
- the reverb and delay stop taking in sound but keep ringing at their build-up level
  (as much of it as you choose), so the space you built carries across the drop and
  fades out with the noise;
- the high-pass opens straight away, so the drop lands with its low end, dry and full.

There's nothing else to automate. Turning Amount down slowly, or from below 50%, isn't
a drop and plays none, and turning it back up past 10% ends the downlifter early.

The **DOWNLIFTER** button beside TRACKS and EFFECTS opens its settings (it's dimmed
while switched off):

- **AFTER THE DROP**: on (the default) or off (the drop cuts everything, as before);
- **LENGTH**: 1/2, 1, 2 (the default) or 4 bars, at the project's tempo and meter;
- **LEVEL** of the noise: 50% is the riser's own level, 100% is 6 dB louder, and 0%
  leaves just the reverb and delay tails;
- **FALL TO**: where the noise ends up (150 Hz by default);
- **REVERB** and **DELAY**: how much of the build-up's reverb and echoes ring on
  through it. 100% (the default) keeps all of it, 50% half (6 dB down), and 0% cuts
  that effect off at the drop.

The downlifter has no high-pass of its own. The noise is band-passed, so it has no low
end to start with, and the reverb and delay tails were filled with the build-up's
high-passed sound, so they keep that cut. The drop itself plays with its full low end.

The noise plays on the MAIN, like the riser; linked TRACKs and RETURNs let their own
reverb and delay ring out. With a riser sample loaded the downlifter is the noise for
now.

## Presets

The preset window in the header (between the name and MAIN) shows the preset in use. Its arrows load the
previous and next preset in the folder; a click on the name opens the **presets panel**
over the plug-in. The panel lists every preset (PreDrop's own marked FACTORY, an LED by
the one in use): click one to load it and keep listening, double-click to load it and
close the panel. Its keys: **SAVE AS** (asks for a name), **UPDATE** (saves the sound as
it is now over the preset in use), **DELETE** (asks first), **IMPORT**, **EXPORT** and
**FOLDER**. **Init** at the top of the list goes back to PreDrop's default sound (the noise
riser and the built-in effects, every setting at its default). A
preset is the sound: every effect's settings and depth, Mix, Output, the riser sample
with its timing, and any VST3 reverb or delay with its own settings. It leaves Amount,
the role and the track levels as they are. Presets are `.predrop` files in
`~/Library/Audio/Presets/Zanders/PreDrop` on a Mac (the app-data folder's
`Zanders/PreDrop/Presets` elsewhere; *FOLDER* opens it). Export writes one
anywhere, to share it; importing one loads it and keeps a copy in the folder. The
name of the preset in use is saved with your set.

PreDrop comes with six presets, written into the folder the first time you open the
menu (delete any you don't want; they won't come back):

| Preset | What it does |
|--------|--------------|
| **Big Room Lift** | A big, bright room and quarter-note echoes over a wide noise sweep: the all-round festival build. |
| **Tight Club Riser** | A steep, slightly resonant high-pass, a short room and ping-pong 1/8 echoes, with a brighter, whistling riser. |
| **Dub Throw** | Long, dark ping-pong 1/4D echoes that pile up, a damped room and only a hint of riser. |
| **Resonant Sweep** | The high-pass climbs steep and resonant to 2.4 kHz, with a narrow, whistling riser and short 1/16 echoes. |
| **Ambient Swell** | A huge, open room with pre-delay, slow half-note echoes and a low, wide riser; Mix at 90%. |
| **Subtle Tension** | Everything gentle: a smaller room, soft 1/8 echoes, a quiet riser and a light high-pass. |

## Choosing which tracks get which effects

Put PreDrop on your **master**: it's the **MAIN**, and on its own it works on the whole
mix. To give only some tracks the effects, **add PreDrop to those tracks**: with a
main already in the set, a new PreDrop joins as a **TRACK** by itself. From then on
the main keeps the Amount knob, the effect depths and the riser, and the linked tracks
apply the high-pass, reverb and delay, so the drums (with no PreDrop) stay dry.

In the main's **TRACKS** panel each linked track has an **HPF / REV / DLY** level (plus
an **ALL** row per column): its share of the main's depth for that effect, 100% by
default and "off" at 0%. Drag a level up or down, click to toggle off / 100%,
double-click to reset. So the guitar can get all the reverb, the piano 40% of it, and
everything follows one knob (or one automation lane). A track's levels are its own
parameters, so they save with the set and can be automated per track (they're also on
the TRACK's own face, along with its name: the host's, or double-click to type one).

**Without a PreDrop on every track: use a return.** Put PreDrop on a **return track**
and choose **RETURN** from its header pill. It adds reverb and delay, wet only, to
whatever the tracks send it, following the main at the same calibrated level; each
track's **send knob** in Ableton is its amount. (The high-pass can't work this way,
since it has to sit on the track itself, and the amounts live on the send knobs
rather than in PreDrop's list.) TRACKs and RETURNs can be mixed freely.

The header pill shows each PreDrop's role and opens a menu to change it: **MAIN**
(on your master), **TRACK** (on a track), **RETURN** (on a return track). A TRACK with
no main passes its audio through untouched, and a RETURN with no main is silent.
(Linking works because hosts like Ableton Live run every plugin instance in one
process.)

## Your own reverb and delay

Open **EFFECTS**: the pills under the **REVERB** and **DELAY** knobs choose what
PreDrop uses as its reverb and its delay: **Built-in** (default), any **VST3 effect**
from your plug-in folders, or one you browse to. Pick one and its window opens so you
can shape its sound (reopen it from the pill's menu). Set it to **100% wet**: PreDrop
feeds it the high-passed signal and brings its output in at the same calibrated level
as the built-in effect, so Amount, the depth knobs and per-track levels all keep
working (the pill turns amber and says *100% WET?* if it hears the dry signal
coming through). The plug-in and its settings are saved with your set; on a computer
where it isn't installed, the built-in effect plays and the pill says *MISSING*, and
its settings are kept for when it is. TRACKs and RETURNs have the same pills, under
their REVERB and DELAY levels.

With the built-in effects, Amount also grows the room and the delay feedback (see
Shaping the built-in effects above); with your own plug-in it sets the level, while
the plug-in's own knobs set its sound. A
plug-in that reports latency adds that much pre-delay to its effect (reverbs and
delays rarely have any).

## Controls

| Knob        | What it does                                                        |
|-------------|---------------------------------------------------------------------|
| **Amount**  | The macro. Drives the whole build-up from 0% (clean) to 100% (peak). |
| **Mix**     | Global dry/wet so the build-up can sit under the source.             |
| **Output**  | Output trim (dB) to tame the energy that piles up near the top.      |
| **Presets** | The window in the header, between the name and MAIN: the preset in use, arrows to step through them, and the presets panel to load, save, update, delete, export and import presets (see Presets above). |
| **MAIN / TRACK / RETURN** | The header pill: shows this PreDrop's role and opens a menu to change it (see above). |
| **Tracks**  | On the main: what is linked, and each linked track's HPF / REV / DLY level. |
| **Sources** | The pills under the knobs in EFFECTS: what each effect uses (reverb and delay: *BUILT-IN* or one of your VST3 effects; riser: *NOISE* or your own sample, which you can also drop anywhere on the plugin; high-pass: its slope). Each opens that effect's view. On TRACK / RETURN the reverb and delay pills choose their source directly. |
| **Effect views** | REVERB, DELAY, HIGH-PASS: the source and the built-in effect's settings (see Shaping the built-in effects above). BACK returns to EFFECTS. |
| **Downlifter** | The button beside TRACKS and EFFECTS: what plays after the drop, its LENGTH, LEVEL, FALL TO, how much REVERB and DELAY ring on, and AFTER THE DROP to switch it off (see The downlifter above). BACK returns to the curve. |
| **Riser view** | The sample with its bars and beats (drag it to stretch it, drag its loop end to set the bars), its source (*Load riser sample...* / *Use built-in noise*), BPM, BARS, meter, MATCH PROJECT and KEEP PITCH (see Riser timing above); or, with the noise, its START, END and RESONANCE. BACK returns to EFFECTS. |
| **Effects** | Per-effect depth for Reverb, Delay, Riser and High-Pass. 50% (default) is the balanced level, 0% switches that effect off, 100% doubles it (+6 dB; the high-pass goes from 800 Hz to 3.2 kHz). |

## Building

JUCE is pulled automatically via CMake `FetchContent` (pinned to `8.0.4`), as is
[Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch)
(`1.4.0`, MIT licence), which time-stretches the riser sample to the project's tempo:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

In locked-down / offline environments, point at a local JUCE checkout instead:

```sh
cmake -B build -DJUCE_PATH=/path/to/JUCE
```

Built plugins land under `build/PreDrop_artefacts/`.

On Windows, with [Inno Setup](https://jrsoftware.org/isinfo.php) 6.3 or later
installed, `packaging/windows/build-installer.ps1` then builds the installer into
`dist/`. On a Mac, `packaging/macos/build-installer.sh` and
`packaging/macos/build-uninstaller.sh` build the installer and uninstaller there.

The plug-ins run on macOS 10.13 or later: `CMakeLists.txt` sets
`CMAKE_OSX_DEPLOYMENT_TARGET`, because left unset it follows the SDK (macOS 26 with
Xcode 26) and the binaries refuse to load on anything older.

### AAX (Pro Tools)

On macOS and Windows the build also makes an AAX plug-in,
`build/PreDrop_artefacts/Release/AAX/ZandersPreDrop.aaxplugin`. Linux has no AAX, so
it builds VST3 and Standalone only. JUCE 8 ships the AAX SDK in its
`juce_audio_plugin_client` module, so there is nothing extra to download.

The AAX offers mono and stereo inserts. Multi-mono and AudioSuite are switched off:
both would create extra PreDrop instances that join the track link on their own.

Pro Tools only loads AAX plug-ins signed with PACE's wraptool. An unsigned build
(every local build, and every CI build without the signing secrets) loads only in
**Pro Tools Developer**, which Avid gives to members of its AAX developer programme.
To try it, copy the `.aaxplugin` to `/Library/Application Support/Avid/Audio/Plug-Ins`
(macOS) or `C:\Program Files\Common Files\Avid\Audio\Plug-Ins` (Windows) and open
Pro Tools Developer.

#### Signing

The release workflow signs the AAX with PACE's `wraptool` when these repository
secrets are set. The three PACE secrets turn it on: with none of them set the AAX
isn't PACE-signed (with a notice in the run), whatever certificates are set for the
macOS plug-ins, app and installer (see
[Signing the macOS release](#signing-the-macos-release)):

| Secret | Used for |
|---|---|
| `PACE_ACCOUNT`, `PACE_PASSWORD` | Your PACE / iLok developer account |
| `PACE_WCGUID` | The wrap configuration GUID PACE gives you for PreDrop |
| `APPLE_CERTIFICATE_P12`, `APPLE_CERTIFICATE_PASSWORD` | Base64 of your Developer ID Application certificate (`.p12`) and its password (macOS) |
| `APPLE_SIGN_ID` | That certificate's identity, e.g. `Developer ID Application: Name (TEAMID)` (macOS) |
| `WINDOWS_CERTIFICATE_PFX`, `WINDOWS_CERTIFICATE_PASSWORD` | Base64 of your code-signing certificate (`.pfx`) and its password (Windows) |

If any PACE secret is set but not all of them, or not the platform's certificate,
the release fails rather than quietly shipping an AAX Pro Tools won't load. `wraptool` comes with PACE's Eden tools and needs iLok
License Manager, neither of which GitHub's hosted runners have, so signed releases
need a runner where they are installed. The workflow looks for `wraptool` on the
`PATH`, at PACE's default macOS location, or at the path in the `PACE_WRAPTOOL`
repository variable. Signing works the same by hand:

```sh
wraptool sign --verbose --account <account> --password <password> --wcguid <wcguid> \
  --signid "Developer ID Application: Name (TEAMID)" \
  --in ZandersPreDrop.aaxplugin --out signed/ZandersPreDrop.aaxplugin
```

On Windows, use `--keyfile <cert.pfx> --keypassword <password>` in place of `--signid`.

#### Signing the macOS release

Unsigned, the macOS installer and what it installs make Gatekeeper warn. The release
workflow signs and notarizes them in three steps, each taken when its secrets are set
(all of a step's, or none: a step half set up fails the release) and each needing the
one before:

| Step | Secrets | What it does |
|---|---|---|
| Code signing | `APPLE_CERTIFICATE_P12`, `APPLE_CERTIFICATE_PASSWORD`, `APPLE_SIGN_ID` (the AAX's, above) | Signs the VST3, AU and standalone app with the hardened runtime and a secure timestamp. The app gets JUCE's entitlements from `CMakeLists.txt`: audio input, and loading other developers' VST3s into its effect slots. Without the PACE secrets the AAX is signed the same way, so a notarized installer can carry it (it still only loads in Pro Tools Developer) |
| Installer signing | `APPLE_INSTALLER_CERTIFICATE_P12`, `APPLE_INSTALLER_CERTIFICATE_PASSWORD` | Base64 of your Developer ID Installer certificate (`.p12`) and its password |
| | `APPLE_INSTALLER_SIGN_ID` | That certificate's identity, e.g. `Developer ID Installer: Name (TEAMID)` |
| Notarization | `APPLE_NOTARY_APPLE_ID`, `APPLE_NOTARY_PASSWORD`, `APPLE_TEAM_ID` | The Apple ID, an app-specific password for it and your team ID, for `notarytool`. The installer is submitted, and stapled once Apple accepts it. A PACE-signed AAX is then also signed with the hardened runtime (`wraptool --extrasigningoptions`) |

Every certificate goes into one temporary keychain, deleted at the end of the job.

## Tests

The DSP core (`PreDropEngine`) has a headless, framework-free test harness, and
the processor and editor are tested headlessly too: the real UI is rendered
offscreen in both panel states and at 2x (on Linux this runs under `xvfb-run`):

```sh
ctest --test-dir build --output-on-failure
```

## Layout

```
Source/
  PluginProcessor.{h,cpp}    thin host wrapper + parameters (APVTS)
  ParamIDs.h                 the parameter IDs
  RiserSource.{h,cpp}        the riser sample: loading, saving with the set, rendering it for the engine
  RiserTiming.h              a riser sample's tempo, meter and how it follows the project
  TrackLink.{h,cpp}          this instance's role (MAIN / TRACK / RETURN) and its place in the link
  EffectPlugins.{h,cpp}      the VST3 reverb / delay slots: loading, saving, windows, audio hand-over
  EffectSettings.h           the built-in effects' settings (reverb size, delay time, slopes...) and their parameters
  PresetManager.{h,cpp}      presets: the sound as a .predrop file, saved, loaded, exported and imported
  PluginEditor.{h,cpp}       the editor, in the Zanders rack look: Amount dial, LEDs, curve, faders
  PreDropLookAndFeel.h       which Zanders::LookAndFeel each control uses (the dial, keys, knobs)
  EffectChips.h              HPF/REV/DLY/RIS status LEDs (read-only indicators)
  BuildUpCurve.h             the build-up curve as a 30-column LED meter; second handle on Amount
  PreDropTheme.h             PreDrop's names for the Zanders colours and fonts, value formatting
  PreDropVisualModel.h       pure macro -> indicator math (mirrors mapMacro)
  PreDropEngine.h            host-agnostic DSP core (the effect chain)
  MacroMapping.h             how Amount and the depths map to each effect's targets, and its calibration
  RiserVoice.h               the riser: the noise sweep or the user's sample, following the signal's level
  DropRelease.h              the downlifter: notices the drop, then the falling noise and ringing tails
  RiserSample.h              a user riser sample, resampled / loop-crossfaded / level-matched
  RtHandoff.h                lock-free hand-over of objects to the audio thread
  RawParameters.h            every parameter's live value, found once, read on the audio thread
  RtSafety.h                 PREDROP_RT_NONBLOCKING: arms RealtimeSanitizer on the audio callback
  SavedData.h                decoding a set's saved binary data, refusing sizes it doesn't carry
  HostedEffect.h             a VST3 effect standing in for the reverb / delay, and its window
  EffectSlotButton.h         the reverb / delay source pill: built-in or a VST3, its menu and warnings
  LinkHub.h                  process-wide link between the MAIN and its TRACK / RETURN instances
  TrackMatrix.h              the main's TRACKS panel (applies-to switch, per-track levels)
  TrackPanel.h               what a TRACK / RETURN shows: link status, name, its effect levels
  RiserView.h                the RISER view: waveform with bars and beats, the riser's timing controls
  EffectView.h               the REVERB / DELAY / HIGH-PASS / DOWNLIFTER views: source and settings
  SettingKnob.h              a small knob for one effect setting, with its name and value
  PresetButton.h             the preset window (arrows, name) and the save / delete prompts
  PresetPanel.h              the presets panel: the list and the save, update, delete, import, export keys
  Zanders/                   the shared Zanders Plugins Designs look, kept free of PreDrop specifics:
    ZandersTheme.{h,cpp}       light and dark palettes, the Auto / Light / Dark choice, legend and readout fonts
    ZandersDraw.h              drawing the faceplate's parts: plate, screws, legends, windows, keys, LEDs, knobs
    ZandersLookAndFeel.{h,cpp} JUCE's controls in that look: keys, knobs and the dial, faders, menus
    ZandersThemeSwitch.h       the header's Auto / Light / Dark switch
Tests/
  PreDropEngineTests.cpp        framework-free DSP tests + UI/DSP coupling check
  PreDropVisualModelTests.cpp   framework-free tests for the editor's numeric model
  PluginTests.cpp               processor + editor: params, state, audio, offscreen renders
  rt_check.cpp                  drives the audio callback under RealtimeSanitizer (see CI)
packaging/windows/
  PreDrop.iss                   the Windows installer (Inno Setup): what goes where, each part optional
  build-installer.ps1           builds it from a Release build
  test-installer.ps1            installs it silently, checks every part, uninstalls (CI runners only)
packaging/macos/
  build-installer.sh            the macOS installer, every bundle non-relocatable (see its header)
  uninstall.sh                  removes PreDrop: the uninstaller's script, or run with sudo
  build-uninstaller.sh          wraps uninstall.sh in a double-clickable uninstaller .pkg
  test-installer.sh             installs for real beside a decoy copy, uninstalls (CI runners only)
```

## UI

The editor draws the shared **Zanders Plugins Designs** rack look natively in JUCE
(no WebView), on a brushed-metal (light) or black anodised (dark) faceplate that the
header's Auto / Light / Dark switch picks: a knurled **Amount** dial over an engraved
scale, four effect status LEDs (the HPF cutoff, and each other effect's Amount × depth),
the build-up curve as an LED meter you can also drag to set Amount, Mix / Output faders,
the EFFECTS panel of depth knobs, each with its source pill beneath, a view per effect
for its settings (the RISER view also shows the sample's waveform and timing), the
DOWNLIFTER's view, and a preset pill in the header. Indicator values are derived from Amount and
the depths through `PreDropVisualModel`, whose cutoff/engagement math is unit-tested
against `MacroMapping::mapMacro` so the UI never drifts from the DSP. The face is
authored at 360 px and scales proportionally (resizable, fixed aspect ratio).

Legends are set in Barlow Condensed and readouts in IBM Plex Mono when the computer
has them, falling back to the closest it has (Arial Narrow or another condensed sans;
the default mono) — see `Zanders::Fonts` in `Zanders/ZandersTheme.h`. Bundling the
TTFs as `BinaryData` would be a change there alone.

## CI

GitHub Actions builds on Linux/macOS/Windows, runs the unit tests, and validates the
VST3 with [`pluginval`](https://github.com/Tracktion/pluginval) at strictness level 5.
Every OS uses the same pinned pluginval release. The macOS and Windows jobs also
upload the unsigned AAX as its own artifact (`PreDrop-AAX-macOS` /
`PreDrop-AAX-Windows`). The Windows job also builds the installer and tries it out:
a silent install with every part where hosts and Windows look for it, a clean
uninstall, then the VST3 alone. It uploads it as `PreDrop-Windows-Installer`. The
macOS job does the same for the macOS installer and uninstaller: installed for real,
with a decoy copy of PreDrop elsewhere on the disk that it must leave alone, then
uninstalled with no bundles or receipts left. It uploads both as
`PreDrop-macOS-Installer`.
A RealtimeSanitizer job builds `Tests/rt_check.cpp` with
clang 20 and fails if the audio callback allocates, locks or makes a system call.

When a pull request from `dev` is merged into `main`, the release workflow builds and
tests all three platforms and publishes a GitHub Release containing:

- a Windows x64 installer and ZIP (VST3, AAX and standalone app),
- a Linux x64 tarball (VST3 and standalone app), and
- a universal macOS installer package (Apple Silicon and Intel) and its uninstaller.

The macOS installer puts the VST3 in `/Library/Audio/Plug-Ins/VST3`, the AU in
`/Library/Audio/Plug-Ins/Components`, the AAX in
`/Library/Application Support/Avid/Audio/Plug-Ins`, and the standalone app in
`/Applications`. The Windows installer puts the VST3 in
`C:\Program Files\Common Files\VST3`, the AAX in
`C:\Program Files\Common Files\Avid\Audio\Plug-Ins`, and the standalone app in
`C:\Program Files\ZandersAudio\ZandersPreDrop` with a Start menu entry. Each can be
left out. Settings → Apps, or **Uninstall ZandersPreDrop** in the Start menu, removes
them; on a Mac, `ZandersPreDrop-macOS-Uninstaller.pkg` removes every format, copies of
the plug-ins in a user's own `~/Library/Audio/Plug-Ins` and the installer's receipt,
keeping settings and presets. The ZIP has the same files for
installing by hand. After installation, restart your DAW so it scans the newly
installed plug-in. The Windows installer isn't code-signed yet, so SmartScreen may
warn about it (More info → Run anyway). The AAX is only PACE-signed, and the
macOS release only signed and notarized, when the signing secrets are set (see
[Signing](#signing) and [Signing the macOS release](#signing-the-macos-release)).
