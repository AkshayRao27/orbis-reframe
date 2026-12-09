// SPDX-License-Identifier: MIT OR Apache-2.0
#include <orbis-core/insta360/InsvModels.h>

#include <utility>

namespace orbiscore {
namespace {

// The X5's lens-profile table (field 145), as its videos carry it
// (InsvModel::lensProfiles): the image height in mm by the off-axis angle in
// degrees, and the field of view. The three guards carry the same curve.
const LensProfile kX5LensProfiles[] = {
    {"bare", {0, 0.03159, -8.4149999999999999e-05, 2.2010000000000002e-06, -1.284e-08, 0}, 200},
    {"ProtectorA",
     {0, 0.032190650500000001, -9.3724499999999993e-05, 2.5248e-06, -1.4999999999999999e-08, 0},
     195},
    {"ProtectorS",
     {0, 0.032190650500000001, -9.3724499999999993e-05, 2.5248e-06, -1.4999999999999999e-08, 0},
     195},
    {"ProtectorAS",
     {0, 0.032190650500000001, -9.3724499999999993e-05, 2.5248e-06, -1.4999999999999999e-08, 0},
     195},
    {"InvisibleDiveWater",
     {0.00023800000000000001, 0.031119999999999998, 7.306e-06, 4.4270000000000001e-07,
      -3.8920000000000002e-09, 0},
     190},
    {"InvisibleDiveAir",
     {0, 0.029933856599999999, 4.8687399999999997e-05, -6.7840000000000004e-07, 1.2e-09, 0},
     190},
};

// The X5's photos' lens correction (Interval series; docs/formats/
// insta360-x5.md §3.6): the same strings as its videos, but the camera's
// own stitch of each photo (record 2) turns lens 1 its own way (yaw +0.43,
// pitch -0.60 deg on 13 photos, ±0.03; on video +0.05 / +0.35), and
// nothing in the trailer says so. The per-clip seam fit pooled over the
// odd and over the even photos of the Demo series (75, Premium guard),
// which agree within 0.01 deg and 0.006 %, the mean of the two: on each
// half the other's fit brings the lenses from 0.53-0.55 to 0.05-0.06 deg
// apart at the seam, where the camera's own turn leaves 0.33-0.35, and
// the new stitcher's seam is the sharpest of those tried
// (own_sharp_band_beside 0.654 against 0.607 uncorrected; 0.718 against
// 0.707 with seam flow).
// One series from one camera.
const SeamCorrection kX5PhotoLensCorrection = {{-0.06, -0.75, 0.01}, {-0.00085, -0.000065}, 0.99925};

const InsvModel kModels[] = {
    {
        .name = "Insta360 X5",
        .maker = "Insta360",
        .imuAxes = "z,-x,-y",
        .standardGuard = "ProtectorS",
        .premiumGuard = "ProtectorA",
        .focalRefW = 5312.0,
        .captureModes = {{3840, "8K"}, {2880, "5.7K"}, {1920, "4K"}},
        .mountDeg = {180.0, 0.0, 0.0},
        .telemetryTickUs = 1.0,
        .clipToken = "_00_",
        .proxyPrefix = "LRV",
        .proxyToken = "_01_",
        .proxyExt = ".lrv",
        .proxyLens0Left = false,
        .timelapseQuatAxes = "y,z,x",
        .midExposure = true,
        .captureLagMs = -0.5,
        .fileLimitSec = 1799.0,
        .photoGravityAxes = "-z,-x,y",
        .lensProfiles = kX5LensProfiles,
        .radialModelsExchanged = true,
        .photoLensCorrection = &kX5PhotoLensCorrection,
    },
    // IMU axes: the X5's "z,-x,-y", confirmed 2026-11-11 on an 8K 30
    // Standard clip with deliberate yaw/pitch/roll (docs/formats/insta360-x6.md):
    // residual_stab --diagnose horizon ~0.4 deg, correction/raw ratio 1.02 at
    // scale 1; residual pan lowest vs z,x,y and -x,y,-z on the same stretch.
    // File names and proxy layout: the X5's (one .insv + .lrv per take; no
    // X6 proxy checked yet). Timelapse orientation:
    // no X6 timelapse seen yet. Capture time: the X5's, unmeasured. Photos:
    // none seen yet.
    {
        .name = "Insta360 X6",
        .maker = "Insta360",
        .imuAxes = "z,-x,-y",
        .focalRefW = 7680.0,
        .captureModes = {{3840, "8K"}, {3008, "6K"}, {1920, "4K"}},
        .mountDeg = {180.0, 0.0, 0.0},
        .telemetryTickUs = 1.0,
        .clipToken = "_00_",
        .proxyPrefix = "LRV",
        .proxyToken = "_01_",
        .proxyExt = ".lrv",
        .proxyLens0Left = false,
        .midExposure = true,
        .captureLagMs = -0.5,
    },
    // Measured on three clips from one camera, bare lenses, 8K 30, 6K 30 and
    // 4K 50 (docs/formats/insta360-x4.md). IMU axes: the X5's "z,-x,-y", the
    // only signed permutation that leaves no pan under Direction lock on clips
    // turned about every axis (residual_stab --diagnose; any one sign flipped
    // leaves 3-13 times as much). Capture time: the X5's, the per-clip sync
    // fine-tune finding -0.2 to +0.3 ms on all three. Lens sizes: 3840² 8K,
    // 3008² 6K (the X6's), 1920² 4K. Focal reference: field 27's 7424, which
    // every clip carries. File names and proxy: the X5's (one .insv + .lrv,
    // lens 0 on the proxy's right; playback from the proxy lines up in every
    // mode). Guards: its files carry the X5's profile table; whether the
    // camera's guards are named as the X5's isn't known, so they are looked
    // up in that table as the X5's are. Calibration: the blocks reversed and
    // the distortion terms read as Gyroflow does, which takes the lenses
    // from ~1.4 deg apart at the seam to 0.07-0.15 deg in every mode, with
    // nothing fitted; each alone does less (InsvModel::
    // calibrationBlocksReversed). One camera, so whether every X4 Air writes
    // its blocks so isn't known. Lens correction: none. Radial models as
    // written: read this way, the camera's thumbnail no longer suggests
    // the X5's exchange. Timelapses, photos, the file length: none seen
    // yet.
    {
        .name = "Insta360 X4 Air",
        .maker = "Insta360",
        .imuAxes = "z,-x,-y",
        .standardGuard = "ProtectorS",
        .premiumGuard = "ProtectorA",
        .focalRefW = 7424.0,
        .captureModes = {{3840, "8K"}, {3008, "6K"}, {1920, "4K"}},
        .mountDeg = {180.0, 0.0, 0.0},
        .telemetryTickUs = 1.0,
        .clipToken = "_00_",
        .proxyPrefix = "LRV",
        .proxyToken = "_01_",
        .proxyExt = ".lrv",
        .proxyLens0Left = false,
        .midExposure = true,
        .captureLagMs = -0.5,
        .calibrationBlocksReversed = true,
        .distortionReading = InsvDistortionReading::GrowingTangential,
    },
    // Measured on 23 clips from one camera, every 360 video mode (8K, 5.7K+,
    // 5.7K, 4K up to 100 fps), hand-held (docs/formats/insta360-x4.md). IMU
    // axes: the X5's "z,-x,-y", on a clip turned about every axis under
    // Direction lock: any one sign flipped, or two axes swapped, leaves 3-13
    // times the pan. Capture time: the X5's, the per-clip sync fine-tune
    // finding +0.2 ms. Lens sizes: 3840² 8K, 2880² 5.7K and 5.7K+ alike,
    // 1920² 4K. Focal reference: field 27, which every clip carries and
    // which differs by mode (5632 at 8K and 5.7K+, 5760 at 5.7K and 4K), so
    // no model value. Calibration: the 40-token string only, in an
    // 8000x6000 frame per lens the video is a centred square of
    // (VideoWindowOf), its blocks reversed as the X4 Air's: the lenses
    // 0.13-0.17 deg apart at the seam, 0.5-0.67 in order, and the camera's
    // thumbnail agrees; radial models as written, exchanged no better.
    // Guards: the files record none (field 68 is 6 bare and guarded alike,
    // no profile table), and the X5's profile overshoots the X4's guards,
    // so every lens stitches bare. File names and proxy: the X5's (one
    // .insv + .lrv, lens 0 on the proxy's right; playback from the proxy
    // lines up in every mode, a 25 fps proxy at 100 fps and half the rate
    // at 48 to 60). Timelapses, photos and the file length: none seen yet.
    {
        .name = "Insta360 X4",
        .maker = "Insta360",
        .imuAxes = "z,-x,-y",
        .captureModes = {{3840, "8K"}, {2880, "5.7K"}, {1920, "4K"}},
        .mountDeg = {180.0, 0.0, 0.0},
        .telemetryTickUs = 1.0,
        .clipToken = "_00_",
        .proxyPrefix = "LRV",
        .proxyToken = "_01_",
        .proxyExt = ".lrv",
        .proxyLens0Left = false,
        .midExposure = true,
        .captureLagMs = -0.5,
        .calibrationBlocksReversed = true,
    },
    // A lens per file at 5.7K, proxy LRV_…_11_….insv, telemetry in ms, no
    // lens-guard profiles (docs/formats/insta360-one-x2.md §1, §6, §8). IMU
    // axes: "z,x,y", the X5's turned 180° about sphere X -- measured on both
    // sample takes by fitting the image rotation of four unstabilized views
    // against the gyro (doc §8). Capture time: one lag, the X5's from
    // before its exposure term was found; the ONE X2's own isn't measured
    // (its millisecond timestamps scatter the per-clip sync measurement by
    // about a millisecond, more than its short exposures move it).
    {
        .name = "Insta360 ONE X2",
        .maker = "Insta360",
        .imuAxes = "z,x,y",
        .focalRefW = 2880.0,
        .captureModes = {{2880, "5.7K"}},
        .mountDeg = {180.0, 0.0, 0.0},
        .telemetryTickUs = 1000.0,
        .clipToken = "_00_",
        .secondLensToken = "_10_",
        .proxyPrefix = "LRV",
        .proxyToken = "_11_",
        .proxyExt = ".insv",
        .proxyLens0Left = true,
        .midExposure = false,
        .captureLagMs = -2.3,
    },
    // A 360 drone writing Insta360's .insv (docs/formats/antigravity-a1.md):
    // both lenses in one file, the proxy PRX_….prx with the clip's own name,
    // no lens-guard profiles, field 27 in the file. The 5.2K and 4K lens
    // sizes are from the spec sheet (no clips yet). IMU axes: "-x,y,-z" in
    // the sphere its mount gives, measured on two flight stretches of turns
    // by fitting the image rotation of four unstabilized views against the
    // gyro (1.3 deg from the free fit, gain ~1; raw +y is also where the
    // accelerometer puts "up" in a hover). Attitude: field 69 as on all
    // three sample clips; the camera sits pitched up 9.7 deg in the
    // airframe, fitted from the attitude's rotation against the gyro on all
    // three (9.5-9.9 deg; one unit measured). Lens correction: the median of
    // the per-clip seam fit (orbiscore::EstimateSeamAlignment) over 17 sample
    // clips in every mode, term by term: the lenses 0.14 deg apart at the
    // seam on average, against 0.42 with the file's calibration alone, and
    // the sharpest seam of the corrections tried. One unit measured, its
    // calibration the same in every clip (docs/formats/antigravity-a1.md).
    {
        .name = "Antigravity A1",
        .maker = "Antigravity",
        .imuAxes = "-x,y,-z",
        .focalRefW = 5248.0,
        .captureModes = {{3840, "8K"}, {2624, "5.2K"}, {1920, "4K"}},
        .mountDeg = {-90.0, 90.0, 0.0},
        .telemetryTickUs = 1.0,
        .clipToken = nullptr,
        .proxyPrefix = "PRX",
        .proxyToken = nullptr,
        .proxyExt = ".prx",
        .proxyLens0Left = true,
        .imuMount = {0.5, 0.5, -0.5, 0.5},
        .attitudeTiltDeg = 9.7,
        .lensCorrection = {{0.006, 0.238, 0.468}, {-0.000749, 0.000016}, 0.998714},
        .midExposure = true,
        .captureLagMs = -0.5,
    },
};

// The row for a model without its own (FindInsvModel): what the measured
// rows agree on, and "not known" for what one model alone measured, so no
// model's own corrections land on another camera's files.
// - Agreed on: the IMU axes (the X5's, X6's and X4 Air's), Insta360's mount,
//   the 1 us telemetry tick (X5, X6, X4 Air, A1), the capture time (X5,
//   X4 Air, A1), the X line's file names and preview (X5, X6, X4 Air), and
//   the mode names by lens size (each size named alike in every row that
//   has it).
// - Looked up in the file only: the guard profiles' names, which a file
//   without its own table doesn't find (no lensProfiles), so it stitches as
//   a bare lens.
// - Not known: the focal reference (FindInsvFocalReference takes it from
//   the calibration), the timelapse and photo orientation axes (not
//   stabilized, not levelled), the file length limit (no guess that a part
//   is missing), any lens correction, the exchanged radial models.
const InsvModel kOtherInsta360 = {
    .name = "general Insta360",
    .maker = "Insta360",
    .imuAxes = "z,-x,-y",
    .standardGuard = "ProtectorS",
    .premiumGuard = "ProtectorA",
    .captureModes = {{3840, "8K"}, {3008, "6K"}, {2880, "5.7K"}, {1920, "4K"}},
    .mountDeg = {180.0, 0.0, 0.0},
    .telemetryTickUs = 1.0,
    .clipToken = "_00_",
    .proxyPrefix = "LRV",
    .proxyToken = "_01_",
    .proxyExt = ".lrv",
    .proxyLens0Left = false,
    .midExposure = true,
    .captureLagMs = -0.5,
};

} // namespace

std::span<const InsvModel> InsvModels() { return kModels; }

void ApplyInsvModelCalibration(const InsvModel& model, CameraCalibration& calib) {
    if (calib.lensesExt.size() != 2)
        return;
    if (model.calibrationBlocksReversed) {
        std::swap(calib.lensesExt[0], calib.lensesExt[1]);
        for (int i = 0; i < 2; ++i) {
            LensCalibExt& e = calib.lensesExt[i];
            // cx is in the side-by-side frame: the block's lens's half.
            e.cx += (i == 0 ? -0.5 : 0.5) * e.w;
            e.yaw = -e.yaw;
            e.pitch = -e.pitch;
        }
    }
    if (model.distortionReading == InsvDistortionReading::GrowingTangential) {
        for (LensCalibExt& e : calib.lensesExt) {
            // idx 16-23 as the ThinPrism reading put them: p s s s s unread.
            const double i16 = e.p[0], i17 = e.p[1], i18 = e.s[0], i19 = e.s[1], i20 = e.s[2],
                         i21 = e.s[3], i22 = e.unread[0], i23 = e.unread[1];
            // LensProjection's p1 is the pair's term on 2xy in x, p2 the one
            // on r^2 + 2x^2: idx 17 and 16 here.
            e.p[0] = i17;
            e.p[1] = i16;
            e.pr[0] = i19;
            e.pr[1] = i18;
            e.s[0] = i20;
            e.s[1] = i22;
            e.s[2] = i21;
            e.s[3] = i23;
            e.unread[0] = e.unread[1] = 0;
        }
    }
    if (model.radialModelsExchanged)
        ExchangeRadialModels(calib.lensesExt[0], calib.lensesExt[1]);
}

const char* InsvModel::captureMode(int lensWidth) const {
    for (const CaptureMode& m : captureModes)
        if (m.name && m.lensWidth == lensWidth)
            return m.name;
    return "";
}

const InsvModel& FindInsvModel(std::string_view model, bool* known) {
    for (const InsvModel& m : kModels) {
        if (model == m.name) {
            if (known)
                *known = true;
            return m;
        }
    }
    if (known)
        *known = false;
    return kOtherInsta360;
}

InsvFocalReference FindInsvFocalReference(double cropDstW, const InsvModel& model,
                                          const CameraCalibration& calib) {
    if (cropDstW > 0)
        return {cropDstW, "field 27"};
    if (model.focalRefW > 0)
        return {model.focalRefW, "model"};
    if (!calib.lensesExt.empty() && calib.lensesExt[0].w > 0)
        return {calib.lensesExt[0].w * 0.5, "calibration"};
    return {};
}

} // namespace orbiscore
