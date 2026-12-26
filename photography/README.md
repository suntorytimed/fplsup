# fpLSup photography experiments

Host tests from the checkout root

    ./photography/test.sh

Target upstream kxms/fplsup bbec3840826d9f4307d343eefd83ee626416ba70.
No camera module is built. Keep off the working card.

Use uniform linear samples per color plane with calibrated time between sampled rows.
The fit assumes sinusoidal light and at least two cycles. Periodic textures can fool it.
Validate across frames and regions before using on photographs. Phase is in radians
relative to the first sampled row. Do not apply directly to gamma-encoded JPEG data.
Exposure selection assumes continuous Auto ISO, fixed aperture and a supplied list
of supported times. Zero seconds means no feasible candidate. Residual is relative
modulation, not an estimate of absolute scene brightness.

Focus state starts zeroed per subject. Supply elapsed milliseconds, normalized
confidence and error in defocus tolerance units. The 180 ms hold and thresholds
are provisional. Compare direction reversals, keeper rate and reacquisition delay
with matched stock low-light runs. No PDAF or CDAF measurements are assumed.

For each linear color plane, pass left, middle and right strips to analyze_frame.
Each strip starts at the same sensor row. Require the same winning frequency,
modulation no greater than 25%, and normalized coefficient vectors within 0.025.
Use the returned normalized model with correct_row only when hz is nonzero.
Common horizontal textures can still mimic lighting across all three strips.
Validate on multiple frames before enabling automatic camera operation.

REACQUIRE is a one-shot event per low-confidence interval. HOLD after that
event means no new command while the existing search continues.

The integration test passes synthetic 12-, 14- and 16-bit frames through
hdr_fused with identity geometry and known row timing. It checks frequency
selection and corrected strip averages at 100, 120 and 600 Hz. Nonidentity
lens correction changes row coordinates and needs separate validation.

## Low-light decisions

The prototype treats confidence below 0.35 as missing. From 0.35 to below
0.75 it widens the focus tolerance by 0.35 units and requires 80 ms of
same-direction evidence. Strong reversals and large jumps from lock require
40 ms. Both gates require at least two samples. Contributions are capped at
50 ms each and gaps above 120 ms restart the evidence window. Alternating
directions can hold indefinitely. Reset the state on subject change.
Calibrate these provisional thresholds on lens-specific traces before field use.

For manual focus, feed focus_score a fixed linear luminance patch and a noise
estimate in the same units. Display score relative to peak only when peak is
positive. Reset ManualFocus when changing the patch, subject or magnification.
A low score is not a focus confirmation.

In aperture priority, pass the unmodified metered exposure to plan_aperture
each frame. Three consecutive detections must agree. Keep a valid metered
setting unless the candidate reduces predicted modulation by at least 0.05.
When evidence or feasible settings are missing, return control to metering.
Only use residual as a prediction after lock with valid exposure inputs.

## AF-C replay

Run `./photography/compare.sh` in a checkout with commit b15b705 available.
It compares the first host prototype with the working tree on synthetic
30-frame sequences at 33 ms per frame. After lock, weak errors between
1.4 and 1.75 tolerance units now need 150 ms of same-direction evidence.
This lets slow drift break lock without following alternating noise.

For a single subject trace, compile from the repository root:

    cc -std=c11 photography/focus.c photography/replay.c -lm -o /tmp/fpl-replay
    /tmp/fpl-replay < trace.csv

Supply headerless rows of elapsed milliseconds, signed error in tolerance
units and normalized confidence. Output fields are frames, track decisions,
direction reversals, reacquisition requests and milliseconds to first track
(zero if never). Replays do not model lens response. The baseline is the
earlier prototype and cannot establish improvement over Sigma firmware.

## Connected camera check

With the developer package running in Camera Control mode and PyUSB plus
libusb installed, run `python3 usb/modules.py --photo-status` from the checkout.
This reads plugin status and the resident GUI and display reports. Optional
report errors are included in the JSON. A stills page does not identify AF
mode, focus confidence or sensor data. This command never loads a module.

## ARM focus tests

Install unicorn and pyelftools in a Python virtual environment with clang
on PATH. Run `python3 photography/test_arm.py` from the checkout root.
It compiles focus.c without a C library for the display and HDR ARM build
profiles, then exercises the softfp calling convention under emulation.
Tests assume VFP enabled. They do not establish which task can use VFP on
camera, expose AF measurements, or send commands to a lens. The object files
are temporary and are not loadable fpLSup modules.

## CINE versus STILL sharpness

On macOS, `./photography/live.sh` selects the named Sigma UVC device with
FFmpeg, measures the center 128 by 128 patch and prints CSV without storing
images. Defaults to 90 frames at 29.97 fps. This CINE measurement assumes
approximate gamma 2.2 and zero noise compensation. Movement, noise and
processing affect it. Do not infer defocus direction or STILL AF-C from it.

For a separate experimental STILL capture diagnostic, build from the root:

    python3 hdr/build_hdr_plugin.py --out /tmp/score --quality-modes --geometry-diagnostic --still-score --nm /usr/bin/nm
    python3 photography/test_still_arm.py /tmp/score/obj_fpl_hdr_score/still.o
    python3 photography/test_score.py

This produces a standalone FPM1 HDR variant for integration testing. It is
not an SD card package. Do not replace HDR.BIN with the FPM or run two HDR
owners. The default HDR build is unchanged. The opt-in profile repurposes
the context and task fields in the saved GEO1 v4 diagnostic copy for PFS1
and the center score. The live task and context remain unchanged.
On a compatible resident with this variant active, use
`python3 usb/modules.py --still-score` in Camera Control after an HDR shot.
Only a new publication counter indicates a new measurement. Shots bypassing the
geometry callback can leave the previous result. A null result means no
usable fused grid or a black patch. The score is a Q12 brightness-normalized
gradient RMS on the center 32 by 32 of the 2384 by 1584 Bayer-derived grid.
It does not drive the lens, change image samples or measure PDAF confidence.
Hardware timing and the complete on-camera capture path remain unverified.

For the single-selection ZIP builder, add `--still-score` to the existing
`release/build_preview.py --selection` invocation with the normal menu,
firmware and LUT inputs. Requires HDR and developer USB. The HDR owner
starts separately from the display module. Do not stop or replace the
display module to update the HDR owner. The stock v4 capture report is
available through `usb/modules.py --hdr-geometry` without the new score.

## Read-only checks on camera files

Run `python3 photography/check_pair.py /Volumes/Untitled/DCIM` with Pillow
to inspect the two most recent JPEGs and decode secondary HDR images.
On macOS, `python3 photography/score_dng.py FILE.DNG` with rawpy, NumPy
and clang evaluates the STILL score on a black-subtracted 4x4 box average
of the central 128x128 sensor pixels. This is a host proxy. It omits the
camera's distortion mapping and uses different sampling. Compare only
matched subjects, lighting, framing and capture settings.

## Preview 12 combined HDR diagnostic

The HDR-only selection on the tested card uses the combined FZM6 capture
owner even without Hybrid Zoom enabled. Its normal build suppresses the
standalone saved-shot telemetry. The score build publishes a single tagged
word via PHD1 in place of a raw pointer. Read it with the updated host
`usb/modules.py --still-score` after a full-size HDR capture. The scope count
is a callback count, not a shot ID. The value comes from the Bayer stage,
not the final file writer. It can remain unchanged on unsupported paths.
The metric does not operate the lens or perform flicker correction.

Reproduce the candidate on the tested Mac using the same compiler:

    nm=$(xcrun --find llvm-nm)
    python3 hdr/build_hdr_plugin.py --out /tmp/stock --quality-modes --geometry-diagnostic --photo-zoom --nm "$nm"
    python3 hdr/build_hdr_plugin.py --out /tmp/score --quality-modes --geometry-diagnostic --photo-zoom --still-score --nm "$nm"
    python3 photography/prepare_card.py /path/to/backup/FPLBOTH.BIN /tmp/stock/fpl_hdr.fpm /tmp/score/fpl_hdr_score.fpm /tmp/FPLBOTH-score.BIN

The local packager accepts only the pinned card and two byte-identical builds.
The score profile optimizes the HDR metadata mux for size. The packager pads
the module image before its relocation records to keep the resident layout
unchanged. Roll back by restoring the backed-up FPLBOTH.BIN with the camera
powered off and the SD card in a reader. Eject before returning it to the camera.

## Native lens telemetry on macOS

Use native Camera Control with the fpLSup developer USB interface inactive.
The camera should appear as a PTP camera (interface class 6). Use a spare
ordinary card and an electronic focus lens. Close other tethering apps.

    swiftc photography/lens.swift -o /tmp/fpl-lens
    /tmp/fpl-lens
    /tmp/fpl-lens --af > /tmp/af.csv && python3 photography/lens_trace.py < /tmp/af.csv

The default samples position five times. The explicit --af option starts
native autofocus for about two seconds, reads position, requests AF stop
and closes the gimbal session. Keep the camera connected until it exits.
No image capture, direct motor target, remote ConfigApi or mode write is sent.
Protocol reference: https://github.com/ijigen/sigma-fp-bridge/blob/510a5d4/docs/PROTOCOL.md

CSV contains time since the AF request in seconds and lens-specific motor
units, with a pre-request position at zero. The analyzer ignores changes
under 10 units relative to the last accepted position. Motion timestamps
are host observation times, not confirmation of optical focus. The remote
AF request does not report whether it uses AF-C, PDAF or CDAF.

Use `/tmp/fpl-lens --observe > /tmp/passive.csv` for eight seconds of lens
position sampling without sending AF start or stop. Compare an idle trace
with one using a physical shutter half-press. A flat trace alone cannot
distinguish an already focused subject from disabled body controls.
