# Insta360 ONE R file format

**Examined on 86 takes from two cameras (2026-12-10)**, all from the
Dual-Lens 360 Mod at 5.7K, firmware v1.1.43 to v2.0.8. The ONE R's 360 mod
records the ONE X2's way, so this is written as differences from the ONE X2
([`insta360-one-x2.md`](insta360-one-x2.md), "ONE X2 §n" below) and the X5
([`insta360-x5.md`](insta360-x5.md), "X5 §n"). The other mods, and the modes
we have no clip of, are still desk research from Insta360's manuals, its
forum release notes, reviews and Gyroflow's telemetry-parser (Sources).
Markers as in [`README.md`](README.md). The facts come from `ffprobe`,
`insv_trailer_dump` and a trailer and protobuf walk over every take; field
names are telemetry-parser's (X5 §13). The app reads the 5.7K take since
2026-12-10; what's still open is in §9 and §10.

Reference clips (one owner's, not in the repository): two cameras of the
Dual-Lens 360 Mod, A (81 takes) and B (5 takes, firmware v2.0.8 only), 4.5 s
to 21 min 8 s, 5.5 h in all. Every take is the three files of §1, but 16
have no proxy beside them.

| Firmware | Takes | 25 fps | 29.97 fps | H.264 | H.265 | `gamma_mode` | With the LRV |
|---|---|---|---|---|---|---|---|
| v1.1.43 | 33 | 2 | 31 | 4 | 29 | `linear` 14, `log` 19 | 19 |
| v1.2.16, v1.2.64 | 2 | | 2 | | 2 | `linear` | 2 |
| v1.2.66 | 11 | 10 | 1 | | 11 | `linear` | 11 |
| v2.0.0 | 15 | 12 | 3 | 15 | | `linear` 12, `vivid` 3 | 15 |
| v2.0.8 | 25 (B: 5) | 21 | 4 | 21 | 4 | `linear` 21, `vivid` 4 | 23 |

## The camera and its mods

The ONE R (announced at CES on 2020-01-07) is **modular**: a **Core** (the
processor, the screen and the IMU), a **Battery Base**, and one **lens
mod** at a time, held together by a mounting bracket. Each mod is a
different camera as far as the files go: two of them are 360 cameras, two
are flat action cameras.

| Mod | Kind | Lens | Video, top mode | Photo | Files |
|---|---|---|---|---|---|
| **Dual-Lens 360 Mod** | 360, two fisheye lenses back to back | 7.2 mm equivalent, f/2.0 | 5760×2880, 30 fps | 6080×3040 (2:1) | `.insv` (§1); `.insp` and RAW |
| **Split-Lens 360 Mod** (Aerial Edition) | 360, the same two lenses in two halves, one above and one below a drone | as the Dual-Lens ❓ | as the Dual-Lens | as the Dual-Lens | ❓ |
| **4K Wide Angle Mod** | flat | 16.4 mm equivalent, f/2.8 | 3840×2160, 60 fps; 4000×3000, 30 fps | 4000×3000, 4000×2250 | `.mp4`; JPG and RAW |
| **1-Inch Wide Angle Mod** (co-engineered with Leica) | flat, 1-inch sensor | 14.4 mm equivalent, f/3.2 | 5312×2988, 30 fps | 5312×3542, 5312×2988 | `.mp4`; JPG and RAW |

- 📖 Mods, focal lengths, apertures and sizes: the ONE R manual's hardware
  FAQ. Video sizes, photo sizes and formats: its video and photo FAQs.
- 📖 **Editions** at launch (Engadget): Twin Edition (Core, Battery Base,
  the 360 and 4K mods), 4K Edition, 1-Inch Edition, and the Aerial Edition
  for the DJI Mavic Pro or Mavic 2.
- 📖 **Split-Lens 360 Mod**: the Aerial Edition's frame puts one lens
  above the drone and one below it. Its halves also assemble into an
  ordinary 360 camera with the Core and the standard Battery Base. ❓ How
  far apart the two lenses are on the drone (far more parallax at the seam
  than the Dual-Lens mod's), and whether the file says so.
- 📖 **Third-party mods**: Back-Bone Gear's Ribcage conversions of the
  1-Inch and 4K mods take Micro Four Thirds or C-mount lenses (360rumors,
  B&H). They are flat footage with a lens the file knows nothing about.
- 📖 **The ONE RS** (2022) is the ONE R's successor with the same mount: the
  ONE R's mods work on a ONE RS Core, and the ONE RS's 1-Inch 360 Lens
  works on a ONE R Core with the ONE RS Vertical Battery Base (ONE RS
  manual, *Compatibility*). ❓ Which model string such a file states.
- 📖 **The flat mods record `.mp4`** since firmware v1.2.17 (2020-09-30),
  `.insv` before (Digital Photography School, RedShark), in *Basic* mode
  stabilized in the camera or *Pro* mode (`PRO_`-prefixed) for Insta360's
  software. ❓ Whether they carry the `inst` trailer. They are flat video
  for the app; no clip of them here.

## 1. Files ✅

- **The ONE X2's three files** (ONE X2 §1): `VID_…_00_NNN.insv` (lens 0,
  with the trailer), `VID_…_10_NNN.insv` (lens 1, no trailer: a plain MP4
  ending in padding, on all 86) and the proxy `LRV_…_11_NNN.insv`, with
  its own full trailer (all 70 here).
- **The model string is `Insta360 OneR`** (field 2), as telemetry-parser
  matches it. 📖 It doesn't say which mod recorded the file (telemetry-parser,
  for the ONE RS: "every module states the same camera").
- **Field 26** (`file_group_info`) is `{type, index 0, identify ""}`, the
  LRV's index 1, as on the ONE X2. The type is **6 on every 25 fps take and
  0 on every 29.97 fps one**; ❓ what it means (telemetry-parser's enum names
  6 `VideoHdr` ⚠️, but the 25 fps takes needn't be HDR).
- **No split recording**: the longest take, 21 min 8 s at 25 fps, is one
  13.4 GiB file per lens. ❓ Whether a longer one splits, and where.
- No field 7: the recording time comes from the file name, as on the ONE X2.

## 2. Streams

### 2.1 `VID_…_00_` / `_10_` ✅

| index | what | details |
|---|---|---|
| 0 | the lens's fisheye video | **H.264 Main or HEVC**, 2880×2880, 25 or 29.97 fps, ~45-50 Mb/s; H.264 with `has_b_frames=2` |
| 1 | audio | AAC-LC, 48 kHz stereo, 128 or 192 kb/s |
| 2 | `mov_text`, from v1.2.16 | handler `Ambarella EXT`, an empty cue every 100 ms |

- `yuvj420p`, full range, **tagged BT.601 (`smpte170m`) up to v1.2.66 and
  BT.709 from v2.0.0**, on every take of each. Read the matrix from the
  stream, as for every camera.
- **`_10_` is one frame shorter than `_00_` on all 86 takes** (the ONE X2:
  most). ⚠️ Frame n of one is presumably frame n of the other, as there:
  with the model's correction the lenses meet at the seam to about 0.1° on
  takes with motion (§5), which a frame's shift wouldn't allow. Not tested
  shift by shift as on the ONE X2.

### 2.2 `LRV_…_11_` (proxy) ✅

- **736×368, both lenses side by side, the `_00_` lens on the left**, in
  the masters' codec at ~4 Mb/s (the ONE X2's: ~14 Mb/s H.264). One frame
  shorter than `_00_` (two on three H.264 takes).
- ✅ **Lens 0 is the left half on all 70 proxies** (both cameras, six
  firmwares): each half's picture correlates with the same lens's master at
  0.87-0.999 and with the other lens's at −0.43-0.72.

## 3. The `inst` trailer ✅

Framed as on the ONE X2 (ONE X2 §4): footer version 3, no Offsets table.

| hdr id | ONE R | the ONE X2's |
|---|---|---|
| `0x0101` | metadata, ~450 B (§4) | 1.8 kB |
| `0x0200` / `0x0500` | each lens's first frame, **one keyframe in the video's codec: HEVC on the H.265 takes** | H.264 |
| `0x0300` | IMU: 56-byte doubles at 500 Hz to v1.2.66, **20-byte raw samples at ~1 kHz from v2.0.0** (§6) | 56-byte doubles |
| `0x0400` | exposure, 16 B per frame (§7) | the same |
| `0x0700` | **GPS on 22 takes** (both cameras, v1 and v2), 1 Hz ❓ (from a phone or a remote) | absent |
| `0x0900`, `0x0a00` | as the ONE X2's ❓ | |
| `0x0b00`, `0x0c00` | empty, from v1.2.64 | absent |

- ✅ The preview's lens pictures decode as HEVC on an H.265 take; the app
  tries H.264, then HEVC.

## 4. Metadata (protobuf), against the ONE X2 ✅

| # | name | ONE R | notes |
|---|---|---|---|
| 5 | `offset` | **the only calibration** (§5) | |
| 11 | `gps` | 3 doubles: the start fix (latitude, longitude, altitude); zeros or absent on a take without one | the five local takes: a fix on two, zeros on two, absent on one |
| 17 | `original_offset` | absent to v1.2.66, empty from v2.0.0 | |
| 22 | `gamma_mode` | `linear`, `log` (v1), `vivid` (v2) | the colour profile; `log` is the LOG mode (*Modes and sample clips*); ❓ which `linear` is |
| 24 | `first_frame_timestamp` | ms to v1.2.66, **µs from v2.0.0** | v1: 6-11 ms before the nearest exposure stamp (the ONE X2: 5 ms); v2: equal to one, as on the X5 |
| 25 | `rolling_shutter_time` | 35.22 (v1, 25 fps), 23.52 (v1, 29.97), 31.20 (v2, 25), 22.28 (v2, 29.97) ms | one value per firmware generation and rate |
| 28 | `gyro_timestamp` | −12 (v1, 25 fps), −6 (v1, 29.97), +0.35 (v2, 25), +1.5 (v2, 29.97) ms | the same split (§7) |
| 31 | `gyro_calib` | 6 × f64 and the calibration's Unix time in seconds, one per camera | **already applied to the IMU record** (§6) |
| 36 | `first_gps_timestamp` | Unix ms on a take with GPS, field 24's value on one without | the first frame's time on the GPS clock? (§8) |
| 53-56, 111, 112, 145 | the other calibrations, lens profiles | **absent** | the ONE X2 has 53-56 |
| 57, 58, 61-65 | | 57 and 58 from v1.2.66 (the one local take of it), 61-65 from v2.0.0 | **62 `is_raw_gyro` = 1**, 65 `gyro_cfg_info` {32, 2000} |
| 60 | `photo_rot` | absent | |

## 5. Calibration ✅

The ONE R carries **only field 5**, the 16-token `offset` string (X5 §5.2):
per lens `radius cx cy yaw pitch roll`, in a 6080 × 3040 side-by-side frame,
then `6080 3040 3105`. No `offset_v3` and no 56-token string, so no focal
length, distortion or MEI ξ: the app reads it as an **equidistant lens**
(`LensModel::ThetaPoly` with no polynomial terms), `fx = fy = radius / (½ ·
field of view)`, the centres and angles as the ONE X2's `offset_v3` gives
them, scaled by field 27's crop (3040 → 2880 per lens) as there.

| | radius | cx cy | yaw pitch roll |
|---|---|---|---|
| A, lens 0 | 1478.32 | 1515.09 1518.95 | −0.170 0.734 −178.890 |
| A, lens 1 | 1481.11 | 4563.81 1515.97 | 0.742 0.733 0.218 |
| B, lens 0 | 1482.41 | 1512.69 1518.76 | −0.535 0.823 −179.155 |
| B, lens 1 | 1478.06 | 4558.04 1523.27 | 0.655 0.816 0.380 |

- **One string per camera**: A's 81 takes over five firmwares carry the
  same, B's 5 theirs.
- ✅ **The field of view: 194°**, the angle the string's radius stands for,
  which the file doesn't give (`InsvModel::parametersFovDeg`). golblick
  fits it by lens agreement and against Insta360 Studio's exports (Sources);
  here the per-clip seam fit's radius term, which a wrong angle would move,
  is +0.06 % at the median on camera A's 81 takes and +0.03 % on camera
  B's 5 (−0.21 to +0.79 % per take), so 194° holds on both units to about
  0.1°.
- ⚠️ **The angle is in the app's reading of the radius.** The radius is
  scaled as the MEI strings' `fx` are, by field 27's window (2880 px a
  lens), and the centres by the 6080 × 3040 frame (3040 a lens). If the
  radius is in the frame's pixels like the centres, the same lens is
  194° · 2880 / 3040 ≈ 184° across that circle; the stitch is the same
  either way, since the angle was fitted in this reading. ❓ Which pixels
  the radius is in, and so whether golblick's 194° (Sources) confirms this
  value or only comes close to it.
- ✅ **The reading**: the angles taken as the ONE X2's (the roll less 90°,
  lens 0 turned 180°) give an upright, level stitch (checked by eye on
  camera A), and the per-clip seam fit (`stitch::MeasureClipSeam`, first
  10 s) finds lens 1 within about a degree on every take.
- ✅ **The lenses are still apart at the seam with the file's calibration
  alone**, on every take: 0.38° on average (0.08-0.60°; first 10 s, 8
  frames each, `orbis_stitch --seam-offset`). The fit turns lens 1 by
  yaw +0.78 (−0.14 to +2.50), pitch −0.65 (−2.50 to +0.75), roll +0.05°
  at the median; its centre and radius terms stay within 0.25 %. The
  ONE X2 shows the same kind of tilt (ONE X2 §7). Studio places camera A's
  lenses where field 5 says on stills (golblick, against 14 exported
  scenes, 0.03°), so ❓ where the video's turn comes from.
- ✅ **A lens correction for the model** (`InsvModel::lensCorrection`,
  measured 2026-12-10): lens 1 turned (+0.49, −0.98, +0.05)°, its turn
  only: yaw and pitch the mean of the two cameras' own medians of the
  per-clip fit, roll the median over all 86 takes. ⚠️ The two cameras'
  medians differ (yaw +0.79 / +0.19°, pitch −0.63 / −1.33°), so part of
  the turn is each unit's; each camera counts as one sample of the model,
  where the median over all takes would be mostly camera A's (81 of 86).
  Scored the same way on every take:

  | correction | camera A (81) | camera B (5) | worse than none |
  |---|---|---|---|
  | none | 0.388° | 0.304° | |
  | the median turn over all takes (+0.78, −0.65, +0.05)° | 0.120° | 0.193° | 3 takes |
  | the median, centre and radius too | 0.122° | 0.231° | 2 |
  | **the mean of the two cameras' medians (the row's)** | **0.171°** | **0.162°** | 2 |
  | camera A's own median | 0.119° | 0.259° | 3 |
  | camera B's own median | 0.306° | 0.159° | 15 |

  The median over all takes does a little better on camera A and worse
  on B. On 20-30 s of each take long enough (80), frames it wasn't fitted
  on, it went 0.364 → 0.111° on camera A and 0.299 → 0.177° on camera B,
  worse on 4; the row's value isn't scored that way yet. Checked again
  on four takes (three of A's, one of B's; first 10 s, 8 frames): none
  0.54 / 0.59 / 0.33 / 0.37°, the median 0.35 / 0.16 / 0.11 / 0.27°, the
  row's 0.30 / 0.17 / 0.13 / 0.25°. A third camera may be left further
  apart than either; the per-clip seam correction still fits a clip on
  its own.
- ✅ **The frame cuts the circle** (measured 2026-12-10). The 2880² frame
  shows the circle's sides only to ~1440 px from its centre; its rim is at
  ~1500 px (~98°), and the corners are black. With the calibration's
  centres a lens leaves its frame at **94.0°** off axis (camera A; B: 93.8°),
  inside the stitch's blend band (90 ± 7.5° at the default 200° field of
  view, with no lens-profile table). A lens sampled past it drops out of
  the blend at once, which showed as a thin line on each side of the seam
  where the frame ends, most visibly in plain areas with the seam flow
  off. The stitch ends its band at the frame's edge
  (`FisheyeStitcher::configure`): ±4.0° on camera A, ±3.8° on B.
- ⚠️ **No lens curve.** The equidistant model is exact only at the axis and
  where the seam fit checks it, at ~97°. A curve fitted against Insta360
  Studio's stitch of ONE R stills (golblick's `insta360-agent-notes.md`,
  *The lens is not exactly equidistant*) puts directions up to 1.45° off
  the equidistant model at 70-80° from the axis, and 0.7° at 86°. Not
  measured here: the seam can't see it.

## 6. The IMU ✅

- **Two layouts by firmware**, told by field 62: to v1.2.66 the ONE X2's
  56-byte doubles (accel in g, gyro in rad/s) at **500 Hz, ms
  timestamps**; from v2.0.0 the X5's 20-byte raw samples scaled by field 65
  at **~995 Hz, µs timestamps** (853-995 Hz on the v2.0.0 takes ❓).
- The IMU starts 0.2-1.8 s before the first frame.
- ✅ **The camera's own calibration is already applied** (field 31, checked
  2026-12-10 on the five local takes). Field 31 holds six values between
  0.0007 and 0.031 and the time it was made: one set per camera, made again
  on camera A between v1.1.43 and v1.2.66. A take with no motion (v1.2.66,
  31 s) reads under 0.001 rad/s (0.06°/s) on each gyro axis, while five of
  its camera's six values are 0.004-0.028, whichever three are the gyro's:
  they aren't to be subtracted again. The stabilizer's own bias fit takes
  whatever is left.
- At rest the accelerometer reads 0.99-1.01 g on camera A (v1) and
  0.97-0.98 g on camera B (v2, scaled by field 65). The levelling uses its
  direction only.
- ✅ **Axes `-z,x,-y`** (sphere X ← −raw z, Y ← raw x, Z ← −raw y): the
  ONE X2's `z,x,y` turned 180° about sphere Y. The clip report's axis fit
  (`--clip-report --measure`) on six takes with turns, 33 s to 8 min, five
  from camera A (three on v1.1.43, one each on v2.0.0 and v2.0.8) and one
  from camera B (v2.0.8), picks it on every one: 87-99 % of the picture's
  turns explained, 2-17° from the free fit, gyro scale 0.89-1.01. The ONE
  X2's map fits none of them. ⚠️ No clip turned deliberately about each
  axis yet.

## 7. Exposure and sync ✅

- **The telemetry clock's tick depends on the firmware, not the model**: ms
  to v1.2.66, µs from v2.0.0. The app tells it per file from the exposure
  record, whose entries are one frame apart (40 or 33-34 ms; 40000 or
  33366 µs): the tick whose step matches the frame period within 5 %
  (`orbiscore::ReadInsvTelemetryTickUs`). It picks one, and the
  firmware's, on all 86 takes (46 ms, 40 µs). A file whose exposure record
  says neither opens without motion, marks or GPS, with a warning.
- **The frame's time is field 24 + field 28 + the ONE X2's −2.3 ms**, as
  for the ONE X2 (ONE X2 §9), with the tick read per file. Field 24 is 6-11
  ms before the nearest exposure stamp on v1 (the ONE X2: 5 ms) and equal
  to one on v2; field 28 is −12 / −6 ms on v1 (25 / 29.97 fps) and +0.35 /
  +1.5 ms on v2. ⚠️ The per-clip sync fine-tune (`stitch::MeasureClipSync`)
  finds −6.1 ms on one v1 take (6 % lower residual) and −1.5 to +1.5 ms
  with no real gain (0-1 %) on three others; two had too little detail.
  That doesn't tell the ONE R's lag from the ONE X2's, so the row keeps it
  and the fine-tune corrects each clip.
- The readout time (field 25: 35.2 / 23.5 ms on v1 at 25 / 29.97 fps,
  31.2 / 22.3 ms on v2) is used as read, as on the ONE X2; ❓ not measured
  on its own here. golblick finds each lens read top to bottom over it on
  15 ONE R clips with fast turns (Sources).

## 8. GPS ⚠️

Record `0x0700` holds fixes at 1 Hz on 22 takes, but nothing places them on
the video's clock (no field 98, no flight speed to match), so the app
doesn't use them and says so. ❓ Their source and how they line up.

- ⚠️ **Field 36 may place them** (checked 2026-12-10 on the five local
  takes). On the four with record `0x0700` it is a Unix time in ms, and
  the first fix follows it by 2.3-3.1 s; on the one without, it equals
  field 24, the first frame's time on the device clock. So it is likely the
  first frame's time on the GPS clock, which would put a fix at
  `fix time − field 36` in the video. Not checked against motion: the fixes
  are few for that. They cover only the start of each take, with gaps:
  4 fixes over 3 s of 209 s, 29 over 28 s of 31 s, 45 over 107 s of 631 s
  (gaps up to 26 s), 14 over 59 s of 498 s. Speeds are walking pace or
  below.

## Modes and sample clips

The Dual-Lens 360 Mod's modes 📖 (the ONE R manual's video and photo FAQs,
the firmware notes), with our clips. The status words are the X5's (X5
§3.4).

| Mode | Spec | Files | Our clips | Status |
|---|---|---|---|---|
| 360 Video 5.7K | 5760×2880, 30 / 25 / 24 | `_00_` + `_10_` + `LRV_…_11_` | 86 takes, 45 at 25 and 41 at 29.97, H.264 and H.265, two cameras | enough at 25 and 30; **24 wanted** |
| 360 Video 4K | 3840×1920, 50 / 30 | ❓ one file or two | none | **wanted**: the layout below 5.7K |
| 360 Video 3K | 3008×1504, 100 | ❓ | none | wanted |
| HDR Video | ❓ | | ❓ (field 26, §1) | **wanted**, labelled |
| LOG | | | 19 takes (v1.1.43, 29.97) | opens and stitches; field 22 `log`. Insta360 publishes a LUT for it: `DUAL-LENS-360.CUBE` (65³) in its ONE R LUT pack, with `1-INCH.CUBE` and `4K-WIDE-ANGLE.CUBE` for the flat mods. ❓ not yet tried on a LOG take |
| Vivid | | | 7 takes (v2, 29.97) | opens and stitches |
| Timelapse, TimeShift, Bullet Time | | | none | wanted |
| Split recording | | ❓ | none: 21 min 8 s is one file | wanted, low |
| Split-Lens 360 Mod | as the Dual-Lens | ❓ | none | **wanted**: its seam at the long baseline |
| 360 Photo | 6080×3040 | `.insp`; RAW | none | wanted, low (the app's photo series need the IMU's tick, which a photo doesn't show) |
| Lens guards | | | ❓ whether ours had them | **one clip with, one without** |
| IMU axes | | | six takes with turns (§6) | **a clip with deliberate turns about each axis** |

## 9. What the app reads

Read (2026-12-10):
- **The take's three files** as on the ONE X2 (ONE X2 §11), with the row's
  names; a single-stream `_00_` file whose `_10_` is missing gets the ONE
  X2's message.
- **The calibration from field 5**, as an equidistant lens at 194° (§5),
  the stitch otherwise the ONE X2's, its blend band ending where the frame
  cuts the circle (§5).
- **The telemetry tick per file** (§7).
- **The preview** from records 0x200 / 0x500, H.264 or HEVC (§3).
- **The IMU axes `-z,x,-y`** (§6), the ONE X2's capture time (§7), and a
  lens correction for the model (§5).
- **The colour profile** (field 22): `log` is the log profile LOG, so a LOG
  clip shows it in Media information and asks for its LUT in the Colour
  section, as an X5 I-Log clip does (since 2026-12-10).

## 10. Open questions

1. What field 26's type says (6 at 25 fps, 0 at 29.97), and which mode
   `gamma_mode` `linear` is.
2. The 4K and 3K modes' files.
3. How much the lens departs from equidistant inside the circle (§5): a
   comparison with Insta360 Studio's stitch of a frame.
4. Where the GPS fixes come from, and whether field 36 lines them up (§8).
5. Whether a longer take splits.

## Before it's supported

How far the ONE R is from the checks in [*When a camera is supported*](README.md#when-a-camera-is-supported):
it stays experimental until all five hold.

| Check | Where it stands |
|---|---|
| Run by the maintainer | **open**: a contributor's clips, measured on the CPU |
| Stitch measured | **open**: the seam measured on every take (§5); a check against Insta360 Studio's stitch |
| Motion axes | **open**: `-z,x,-y` from six takes with turns, both cameras (§6); a clip turned deliberately about each axis wanted |
| Modes | **open**: 5.7K at 25 and 30, LOG and Vivid open; 4K, 3K, HDR and the others have no clip (*Modes and sample clips*) |
| Lens guards | **open**: one clip with and one without wanted |

## Sources

- Insta360 LUT downloads (the ONE R's LUT pack, `Insta360 ONE R LUT.zip`,
  three 65³ `.cube` files, dated 2025-04-22):
  <https://www.insta360.com/download/i-log>
- Our clips (above), 2026-12-10: `ffprobe`, `insv_trailer_dump`, a trailer
  and protobuf walk following X5 §4–§5, the app's clip report.
- Insta360 ONE R online manual, FAQ: hardware, video, photo:
  <https://onlinemanual.insta360.com/oner/en-us/faq/specs/hardware>,
  <https://onlinemanual.insta360.com/oner/en-us/faq/specs/video>,
  <https://onlinemanual.insta360.com/oner/en-us/faq/specs/photo>
- Insta360 ONE RS online manual, compatibility with the ONE R's mods and
  Core: <https://onlinemanual.insta360.com/oners/en-us/faq/compatibility/modules>
- Insta360 forum, ONE R firmware release notes (v1.1.30 to v1.3.8):
  <https://forums.insta360.com/section/14/post/1362/>, update highlights
  <https://forums.insta360.com/section/14/post/3255/> and
  <https://forums.insta360.com/section/14/post/11693>
- Engadget, the launch at CES (editions, the Aerial Edition):
  <https://www.engadget.com/2020-01-07-insta360-one-r-leica-modular-action-cam.html>
- Camera House, Aerial Edition for the Mavic 2 (the Split-Lens mod):
  <https://www.camerahouse.com.au/insta360-one-r-aerial-edition-for-dji-mavic-2-including-split-lens-360-mod>
- Digital Photography School, review (`.insv` before the update, `.mp4`
  after): <https://digital-photography-school.com/insta360-one-r-review-an-action-camera-with-a-twist/>
- RedShark News, 1-Inch Edition review:
  <https://www.redsharknews.com/insta360-one-r-1-inch-edition-review-action-cameras-dont-get-much-better-than-this>
- 360rumors, Back-Bone's Micro Four Thirds mods:
  <https://360rumors.com/insta360-one-r-micro-four-thirds/>; B&H, Back-Bone's
  DIY kit for the 4K mod:
  <https://www.bhphotovideo.com/c/product/1632904-REG/back_bone_gear_bbinsta_4km_ribcage_mod_kit_for.html>
- Gyroflow telemetry-parser (commit `0c14d5e`, 2026-12-02),
  `src/insta360/mod.rs` (model strings, IMU orientation) and
  `src/insta360/rig.rs` (one lens per file):
  <https://github.com/AdrianEddy/telemetry-parser>
- golblick, the ONE R's lens curve against Insta360 Studio's stitch:
  <https://github.com/AkshayRao27/golblick/blob/main/docs/formats/insta360-agent-notes.md>
