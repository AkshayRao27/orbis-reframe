# Insta360 ONE R file format

**Desk research (2026-12-08), no ONE R file examined.** From Insta360's
ONE R and ONE RS online manuals, its forum release notes, reviews,
Gyroflow's telemetry-parser and lens-profile database, and press coverage
(Sources). The ONE R's 360 mods are of the ONE X2's generation, so this is
written as differences from the ONE X2
([`insta360-one-x2.md`](insta360-one-x2.md), "ONE X2 §n" below) and the X5
([`insta360-x5.md`](insta360-x5.md), "X5 §n"). Markers as in
[`README.md`](README.md).

## The camera and its mods

The ONE R (announced at CES on 2020-01-07) is **modular**: a **Core** (the
processor, the screen, and, presumably, the IMU), a **Battery Base**, and one
**lens mod** at a time, held together by a mounting bracket. Each mod is a
different camera as far as the files go: two of them are 360 cameras, two
are flat action cameras.

| Mod | Kind | Lens | Video, top mode | Photo | Files |
|---|---|---|---|---|---|
| **Dual-Lens 360 Mod** | 360, two fisheye lenses back to back | 7.2 mm equivalent, f/2.0 | 5760×2880, 30 fps | 6080×3040 (2:1) | `.insv`; `.insp` and RAW |
| **Split-Lens 360 Mod** (Aerial Edition) | 360, the same two lenses in two halves, one above and one below a drone | as the Dual-Lens ❓ | as the Dual-Lens | as the Dual-Lens | ❓ |
| **4K Wide Angle Mod** | flat | 16.4 mm equivalent, f/2.8 | 3840×2160, 60 fps; 4000×3000, 30 fps | 4000×3000, 4000×2250 | `.mp4`; JPG and RAW |
| **1-Inch Wide Angle Mod** (co-engineered with Leica) | flat, 1-inch sensor | 14.4 mm equivalent, f/3.2 | 5312×2988, 30 fps | 5312×3542, 5312×2988 | `.mp4`; JPG and RAW |

- 📖 Mods, focal lengths, apertures and sizes: the ONE R manual's hardware
  FAQ ("There are currently 3 ONE R lens Mods": 4K Wide Angle, Dual-Lens
  360, 1-Inch Wide Angle). Video sizes, photo sizes and formats: its video
  and photo FAQs.
- 📖 **Editions** at launch (Engadget): Twin Edition (Core, Battery Base,
  the 360 and 4K mods), 4K Edition, 1-Inch Edition, and the Aerial Edition
  for the DJI Mavic Pro or Mavic 2. Retailers list a 360 Edition too (❓
  its contents; presumably Core, Battery Base and the 360 mod).
- 📖 **Split-Lens 360 Mod**: the Aerial Edition's frame puts one lens
  above the drone and one below it, so the drone is outside both lenses'
  pictures. Its halves also assemble into an ordinary 360 camera with the
  Core and the standard Battery Base. A retailer says it "has all the same
  features as the Dual-Lens 360 Mod except that it is not waterproof". The
  drone mount needs the Vertical Battery Base. ❓ How far apart the two
  lenses are on the drone (a much longer baseline than the Dual-Lens mod's,
  so far more parallax at the seam), and whether the camera's calibration
  in the file says so.
- 📖 **Sensors**: the 1-Inch mod's is 1-inch (Leica co-engineered, 8-bit
  100 Mb/s per RedShark's review). A retailer lists the Aerial Edition with
  an 18 MP 1/2.3" sensor, which fits the 360 mod's 6080×3040 photo (18.5
  MP); ❓ the 4K mod's sensor. T3's review gives the 360 mod 12 MP photos;
  the manual's 6080×3040 is the better source.
- 📖 **Third-party mods**: Back-Bone Gear's **Ribcage** conversions of the
  1-Inch and 4K mods take Micro Four Thirds or C-mount lenses (360rumors,
  2020-07-15; a DIY kit for the 4K mod takes M12, CS- or C-mount lenses,
  B&H). Gyroflow has lens profiles for ONE R footage through such lenses
  (Laowa 6 mm and 7.5 mm MFT, Olympus 15 mm, Zeiss Tevidon 10 mm, a
  Back-Bone 6 mm F0.95). They are flat footage with a lens the file knows
  nothing about.
- 📖 **The ONE RS** (2022) is the ONE R's successor with the same mount: the
  ONE R's mods work on a ONE RS Core, and the ONE RS's **1-Inch 360 Lens**
  works on a ONE R Core with the ONE RS Vertical Battery Base and its own
  bracket (ONE RS manual, *Compatibility*). So a ONE R Core can record 360
  video through a lens of the ONE RS generation; ❓ which model string such
  a file states (below), and how the ONE RS's lenses record (no document
  here yet).

## Files and streams

- 📖 ⚠️ **The 360 mods' files are presumably the ONE X2's: one `.insv` per
  lens** (`VID_…_00_NNN.insv` and `VID_…_10_NNN.insv`, ONE X2 §1).
  telemetry-parser's rig code counts the ONE R among "every two-lens body
  before the X4 (ONE X2, ONE R/RS, X3)" that records one lens per file and
  states no layout in its metadata; Fstoppers calls the ONE R's 360 mod "the
  same as the ONE X2". Insta360's file-format table, which says the ONE X2,
  X3 and ONE X write two files at 5.7K and one below, doesn't list the ONE
  R. ❓ Whether 4K and 3K are one file as on the ONE X2, where the `inst`
  trailer is (the ONE X2 has it on `_00_` and the LRV only), and whether
  there is an `LRV_…_11_….insv` proxy.
- 📖 **The flat mods record `.mp4`** since firmware v1.2.17 (2020-09-30):
  *Basic* mode with the camera's own stabilization, *Pro* mode (FlowState,
  the earlier name) a `PRO_`-prefixed file that Insta360's app or Studio
  stabilizes on export. Before that firmware they recorded `.insv`
  (Digital Photography School, RedShark). ❓ Whether the `.mp4` files carry
  the `inst` trailer with the IMU (the Pro mode's export needs the gyro, so
  probably), and whether Basic mode's do.
- 📖 **Codec**: H.264 or H.265, 100 Mb/s (manual: "The video bitrate of
  ONE R is 100Mbps"; RedShark: "100Mbps 8-bit codec"). H.264 became the
  default in v1.1.43 (2020-07-01). ❓ The matrix and range the streams are
  tagged with (the ONE X2's say BT.601, ONE X2 §3.1).
- 📖 **Colour**: LOG on all three mods (the 360 mod: "Supports HDR and LOG
  videos"), Vivid on the 4K and 1-Inch mods since v1.2.17. ❓ Whether the
  LOG curve is the ONE X2's (Insta360 publishes no ONE R LUT that we know
  of).
- 📖 **Photos**: the 360 mod writes `.insp` (6080×3040) and RAW; the flat
  mods JPG and RAW (DNG per the reviews).
- 📖 **Frame sizes beyond the manual's table**: Gyroflow's profiles were
  calibrated on ONE R footage at 3072×1728 and 4352×2448 (1-Inch mod) and
  3072×2304 and 2752×1530 (4K mod), and on 640×360 and 512×288, which look
  like proxies. ⚠️ Probably Pro-mode sizes the manual doesn't list.
- ❓ The 1-Inch mod: the manual says "For shooting in 5.7K, footage must be
  shot in Pro Mode. Basic Mode has a maximum resolution of 5.3K", but lists
  no 5.7K size. Gyroflow has ONE RS 1-Inch profiles named "5.7K" at
  5312×2988.

## The `inst` trailer and the IMU

- 📖 **Model string `Insta360 OneR`** (the trailer's `camera_type`, as
  telemetry-parser matches it; the ONE RS writes `Insta360 OneRS`).
  telemetry-parser notes for the ONE RS that "every module states the same
  camera", so the **model string doesn't say which mod** recorded the
  file: the number of lenses in the calibration, the frame size and the
  number of files have to. That is data the reader fills in, not a branch on
  the model (*Common camera model* in the roadmap).
- 📖 **IMU axes** (telemetry-parser, `src/insta360/mod.rs`): `Xyz` for an
  `Insta360 OneR` file with an `offset_v3` calibration, `yXZ` for one
  without. For the ONE RS it tells the 360 modules apart, because they
  "mount the core, and with it the IMU, otherwise than the one-lens
  modules" (`yXZ` with two lenses, `Xyz` with one); for the ONE R it
  doesn't. ❓ Whether the ONE R's 360 mod writes `offset_v3` (the ONE X2
  does, ONE X2 §7), and whether its IMU sits differently from the flat
  mods' as on the ONE RS: a clip with deliberate turns settles it.
- ❓ The IMU's layout, rate and units (the ONE X2's are doubles at 500 Hz,
  timestamps in ms, ONE X2 §8), the lens profiles, and how the Split-Lens
  mod's calibration describes two lenses far apart.

## Modes and sample clips

The 360 mods' modes 📖 (the ONE R manual's video and photo FAQs, the
firmware notes; Sources). We have no ONE R clip yet. The status words are
the X5's (X5 §3.4).

| Mode | Spec | Files | Our clips | Status |
|---|---|---|---|---|
| 360 Video 5.7K | 5760×2880, 30 / 25 / 24 | `_00_` + `_10_` ⚠️ (+ LRV ❓) | none | **wanted first** |
| 360 Video 4K | 3840×1920, 50 / 30 | one file or two ❓ | none | **wanted**: the layout below 5.7K |
| 360 Video 3K | 3008×1504, 100 | ❓ | none | wanted |
| HDR Video | ❓ resolution | | none | **wanted** |
| LOG | | | none | **wanted**: no published LUT; the curve to identify |
| H.265 encoding | | | none | **wanted** (H.264 is the default) |
| Timelapse | ❓ | | none | wanted |
| Bullet Time | 3K 100 ❓ | | none | wanted |
| Loop Recording | since v1.2.64 | | none | wanted, low |
| Split recording | | ❓ | none | wanted, low: one take over the camera's file limit |
| Split-Lens 360 Mod (Aerial Edition) | as the Dual-Lens mod | ❓ | none | **wanted**: on the drone and assembled as a camera, for the seam at its long baseline |
| ONE RS 1-Inch 360 Lens on a ONE R Core | the ONE RS's | ❓ | none | wanted, low: which model string, and the ONE RS's layout |
| 360 Photo (Standard, HDR, Burst, Interval, Night Shot, Star Shot) | 6080×3040 | `.insp`; RAW | none | wanted, low |
| Live stream, webcam | not recorded to the card | | | none needed |
| Lens guards (the 360 mod's lens protectors) | | | none | **one clip with, one without** |
| IMU axes | | | none | **a moving clip with deliberate turns about each axis**, and one from a flat mod |

The flat mods are flat video for the app (an overlay, or a main clip on a
timeline without a 360 one). Their modes 📖 (the manual's video FAQ), for
the record:

| Mod | Video modes | Sizes and frame rates |
|---|---|---|
| 4K Wide Angle | Standard, HDR, Timelapse, TimeShift; Slow Motion and Starlapse as their own modes since v1.3.8 | 4000×3000 at 30 / 25 / 24; 3840×2160 at 60 / 50 / 30 / 25 / 24; 2720×1530 at 100 / 60 / 30 / 25 / 24; 1920×1080 at 200 / 120 / 60 / 30 / 25 / 24 |
| 1-Inch Wide Angle | Standard, Timelapse, TimeShift (no HDR video) | 5312×2988 at 30 / 25 / 24; 3840×2160 at 60 / 50 / 30 / 25 / 24; 2720×1530 at 60 / 30 / 25 / 24; 1920×1080 at 120 / 60 / 30 / 25 / 24 |

One clip from each flat mod (Basic and Pro mode) is enough to see whether
they carry the trailer; they're low priority.

The most useful first set, 10–30 s each, straight from the card with the
whole folder, as in "Sample clips wanted"
([`README.md`](README.md#sample-clips-wanted)):

1. Dual-Lens 360 Mod, 5.7K 30, hand-held or on a stick, with slow
   deliberate turns left-right, up-down and a roll.
2. The same mod at 4K 30, to see the layout below 5.7K.
3. 5.7K in LOG, and one in H.265.
4. HDR Video.
5. A Split-Lens 360 Mod clip, if anyone has the Aerial Edition.

With the camera's firmware version, the mod, and whether lens guards were
on.

## What the app would need

- The 360 mods: if the files are the ONE X2's, the two-file reader exists
  (ONE X2 §11); the ONE R needs its own row in the Insta360 reader's table
  (names, proxy, IMU axes, calibration), checked on real clips. The
  Split-Lens mod's seam will need its own measurement.
- The flat mods: the flat-video path; their gyro, if the trailer has it,
  would only matter for stabilizing a flat clip, which the app doesn't do.

## Sources

- Insta360 ONE R online manual, FAQ: hardware (mods, focal lengths,
  apertures, sizes), video (modes, sizes and frame rates per mod, file
  formats, Basic and Pro mode, bitrate), photo (modes, sizes, formats):
  <https://onlinemanual.insta360.com/oner/en-us/faq/specs/hardware>,
  <https://onlinemanual.insta360.com/oner/en-us/faq/specs/video>,
  <https://onlinemanual.insta360.com/oner/en-us/faq/specs/photo>
- Insta360 ONE RS online manual, compatibility with the ONE R's mods and
  Core: <https://onlinemanual.insta360.com/oners/en-us/faq/compatibility/modules>
- Insta360 X-series file formats (two files at 5.7K on the ONE X, ONE X2
  and X3; the naming scheme; the ONE R not listed):
  <https://onlinemanual.insta360.com/onex/en-us/operating-tutorials/storage/fileformat>
- Insta360 forum, ONE R firmware release notes (v1.1.30 to v1.3.8: H.264
  by default, `.mp4` and Pro mode, Vivid, loop recording, slow motion):
  <https://forums.insta360.com/section/14/post/1362/>, update highlights
  <https://forums.insta360.com/section/14/post/3255/> and
  <https://forums.insta360.com/section/14/post/11693>
- Engadget, the launch at CES (editions, the Aerial Edition, H.265):
  <https://www.engadget.com/2020-01-07-insta360-one-r-leica-modular-action-cam.html>
- Newsshooter, the September 2020 update:
  <https://www.newsshooter.com/2020/09/15/insta360-one-r-update/>
- T3, Twin Edition review (codec, bitrate, the 360 mod's lens hood):
  <https://www.t3.com/reviews/insta360-one-r-twin-edition-review>
- Digital Photography School, review (`.insv` before the update, `.mp4`
  after, photos, lens protectors):
  <https://digital-photography-school.com/insta360-one-r-review-an-action-camera-with-a-twist/>
- RedShark News, 1-Inch Edition review (8-bit, H.264 / H.265, LOG, DNG):
  <https://www.redsharknews.com/insta360-one-r-1-inch-edition-review-action-cameras-dont-get-much-better-than-this>
- Fstoppers, the ONE RS 1-Inch 360 Edition (the ONE R's 360 mod "the same
  as the ONE X2"):
  <https://fstoppers.com/reviews/reviews-insta360s-1-inch-sensor-upgrade-609082>
- Camera House, Aerial Edition for the Mavic 2 (the Split-Lens mod):
  <https://www.camerahouse.com.au/insta360-one-r-aerial-edition-for-dji-mavic-2-including-split-lens-360-mod>
- 360rumors, Back-Bone's Micro Four Thirds mods:
  <https://360rumors.com/insta360-one-r-micro-four-thirds/>; B&H, Back-Bone's
  DIY kit for the 4K mod:
  <https://www.bhphotovideo.com/c/product/1632904-REG/back_bone_gear_bbinsta_4km_ribcage_mod_kit_for.html>
- Gyroflow telemetry-parser (commit `0c14d5e`, 2026-12-02),
  `src/insta360/mod.rs` (model strings, IMU orientation) and
  `src/insta360/rig.rs` (one lens per file):
  <https://github.com/AdrianEddy/telemetry-parser>
- Gyroflow lens profiles, `Insta360/` (ONE R frame sizes, third-party
  lenses): <https://github.com/gyroflow/lens_profiles/tree/main/Insta360>
