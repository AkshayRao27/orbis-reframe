#include "DjiReader.h"

#include "ReaderUtil.h"
#include "ReportUtil.h"

#include <orbis-core/Log.h>
#include <orbis-core/dji/DjiImu.h>
#include <orbis-core/dji/DjiMeta.h>
#include <orbis-core/dji/DjiModels.h>
#include <orbis-core/stitch/FisheyeProjection.h> // orbiscore::Mat3, rotX / rotY / rotZ
#include <orbis-core/media/StillPicture.h>

extern "C" {
#include <libavformat/avformat.h>
}

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <numbers>
#include <system_error>

namespace camera {
namespace {

namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

constexpr double kDeg = std::numbers::pi / 180.0;

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string avError(int rc) {
    char why[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(rc, why, sizeof(why));
    return why;
}

// An open MP4 and its first djmd track; closed with it.
struct Mp4 {
    AVFormatContext* fmt = nullptr;
    int djmd = -1;
    ~Mp4() {
        if (fmt)
            avformat_close_input(&fmt);
    }
    bool open(const std::string& path) {
        if (avformat_open_input(&fmt, path.c_str(), nullptr, nullptr) < 0) {
            fmt = nullptr;
            return false;
        }
        for (unsigned i = 0; i < fmt->nb_streams; ++i) {
            const AVCodecParameters* p = fmt->streams[i]->codecpar;
            if (p->codec_type == AVMEDIA_TYPE_DATA &&
                p->codec_tag == MKTAG('d', 'j', 'm', 'd')) {
                djmd = static_cast<int>(i);
                break;
            }
        }
        return true;
    }
    std::string tag(const char* key) const {
        const AVDictionaryEntry* e = av_dict_get(fmt->metadata, key, nullptr, 0);
        return e && e->value ? e->value : "";
    }
    // Up to `max` samples of the djmd track, in order (0 = all), into `out`.
    // The other streams are discarded unread. False, with `err`, when the
    // track can't be read to its end: a clip whose metadata stops partway
    // would otherwise look as if it had no motion or GPS after that point.
    bool samples(size_t max, std::vector<Bytes>& out, std::string& err) {
        out.clear();
        if (djmd < 0)
            return true;
        for (unsigned i = 0; i < fmt->nb_streams; ++i)
            fmt->streams[i]->discard = static_cast<int>(i) == djmd ? AVDISCARD_DEFAULT : AVDISCARD_ALL;
        AVPacket* pkt = av_packet_alloc();
        if (!pkt) {
            err = "out of memory reading the DJI metadata";
            return false;
        }
        int rc = 0;
        while ((max == 0 || out.size() < max) && (rc = av_read_frame(fmt, pkt)) >= 0) {
            if (pkt->stream_index == djmd && pkt->size > 0)
                out.emplace_back(pkt->data, pkt->data + pkt->size);
            av_packet_unref(pkt);
        }
        av_packet_free(&pkt);
        if (rc < 0 && rc != AVERROR_EOF) {
            err = "the DJI metadata can't be read: " + avError(rc);
            return false;
        }
        return true;
    }
};

// The file beside `path` with the same stem and extension `ext` (either
// case), "" when there is none.
std::string sibling(const fs::path& path, const std::string& stem, const std::string& ext) {
    std::error_code ec;
    std::string upper = ext;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    for (const std::string& e : {upper, lower(ext)}) {
        const fs::path p = path.parent_path() / (stem + e);
        if (fs::exists(p, ec))
            return p.string();
    }
    return {};
}

// "YYYY-MM-DDThh:mm:ss" from a camera name, DJI_YYYYMMDDhhmmss_NNNN_…;
// "" when it isn't named so.
std::string nameTime(const std::string& name) {
    if (name.size() < 18 || name.compare(0, 4, "DJI_") != 0)
        return {};
    return LocalTimeFromDigits(name.substr(4, 14));
}

// A lens's pose from DJI's yaw / pitch / roll (camera from rig,
// Ry(yaw) Rz(roll) Rx(pitch - 90) in image axes, x right and y down;
// docs/formats/dji-360.md §3) in the stitch's terms (orbiscore::LensPose): its
// lens frame is the image's turned half a turn about the optical axis, so
// lens -> rig is that turn on both sides of the transposed rotation. The
// whole pose goes into the mount; the calibration's own angles stay 0.
orbiscore::LensPose lensPose(const orbiscore::DjiDewarp& d) {
    const orbiscore::Mat3 camFromRig =
        orbiscore::mul(orbiscore::mul(orbiscore::rotY(d.yaw * kDeg),
                                      orbiscore::rotZ(d.roll * kDeg)),
                       orbiscore::rotX((d.pitch - 90.0) * kDeg));
    const orbiscore::Mat3 flip = orbiscore::rotZ(std::numbers::pi);
    const orbiscore::Mat3 m =
        orbiscore::mul(orbiscore::mul(flip, orbiscore::transpose(camFromRig)), flip);
    orbiscore::LensPose p;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            p.mount[r * 3 + c] = m.m[r][c];
    p.rollZeroDeg = 0.0;
    return p;
}

// A lens as the clip description takes it: the theta-polynomial in the
// calibration's fields, its frame as lens `index`'s half of a side-by-side
// frame of two (orbiscore::LensCalibExt's convention), the fifth term beside.
Lens lens(const orbiscore::DjiDewarp& d, int index, const LensSource& source) {
    Lens l;
    l.source = source;
    l.model = orbiscore::LensModel::ThetaPoly;
    orbiscore::LensCalibExt& e = l.calibration;
    e.fx = d.fx;
    e.fy = d.fy;
    e.cx = d.cx + index * d.width;
    e.cy = d.cy;
    for (int k = 0; k < 4; ++k)
        e.k[k] = d.k[k];
    e.p[0] = d.p[0];
    e.p[1] = d.p[1];
    e.w = 2.0 * d.width;
    e.h = d.height;
    e.focalRefW = d.width;
    l.k5 = d.k[4];
    l.pose = lensPose(d);
    return l;
}

// The clip metadata of the first sample, parsed by the product's schema,
// or -- for a product not in the table -- by the first schema that yields a
// calibration.
std::optional<orbiscore::DjiClipMeta> clipMeta(const Bytes& first,
                                               const orbiscore::DjiModel*& model, bool& known,
                                               const std::string& path) {
    const std::string product = orbiscore::DjiProductName(first);
    model = &orbiscore::FindDjiModel(product, &known);
    if (known)
        return orbiscore::ParseDjiClipMeta(first, model->schema());
    for (const orbiscore::DjiSchemaFn schema : orbiscore::DjiSchemas()) {
        auto meta = orbiscore::ParseDjiClipMeta(first, schema());
        if (meta && meta->calibrated) {
            orbiscore::Warn("[camera] %s: \"%s\" isn't a DJI product we have measured; its "
                            "metadata read by %s, the lenses placed as the Avata 360's\n",
                            path.c_str(), product.c_str(), schema().name);
            return meta;
        }
    }
    return orbiscore::ParseDjiClipMeta(first, model->schema());
}

// The clip's frame metadata, every sample, from the clip itself. Not from
// the proxy: it keeps one frame's sample in four (docs/formats/dji-360.md
// §1), and reading only the djmd track of the clip costs about the same.
// nullopt, with `err`, when the track can't be read.
std::optional<std::vector<orbiscore::DjiFrameMeta>> frames(const ClipMetadata& clip,
                                                           std::string& err) {
    Mp4 mp4;
    if (!mp4.open(clip.path)) {
        err = "the file can't be opened again to read its DJI metadata";
        return std::nullopt;
    }
    std::vector<Bytes> samples;
    if (!mp4.samples(0, samples, err))
        return std::nullopt;
    std::vector<orbiscore::DjiFrameMeta> out;
    for (const Bytes& s : samples)
        if (const auto f = orbiscore::ParseDjiFrameMeta(s))
            out.push_back(*f);
    return out;
}

// The GPS track in video time from the frames: a fix wherever the drone's
// part changes (10 Hz on the Avata 360), at the first frame that has it.
orbiscore::GpsTrack gpsTrack(const std::vector<orbiscore::DjiFrameMeta>& f, uint64_t firstFrameUs) {
    orbiscore::GpsTrack t;
    const orbiscore::DjiFrameMeta* last = nullptr;
    for (const orbiscore::DjiFrameMeta& m : f) {
        if (!m.hasDrone || !m.hasPosition)
            continue;
        if (last && last->latitude == m.latitude && last->longitude == m.longitude &&
            last->velocityN == m.velocityN && last->velocityE == m.velocityE &&
            last->altitudeM == m.altitudeM)
            continue;
        last = &m;
        orbiscore::GpsFix x;
        x.timeMs = static_cast<int64_t>(
            std::llround((static_cast<double>(m.timestampUs) - static_cast<double>(firstFrameUs)) /
                         1000.0));
        x.latitude = m.latitude;
        x.longitude = m.longitude;
        x.altitudeM = m.altitudeM;
        x.speedMps = std::hypot(m.velocityN, m.velocityE);
        x.headingDeg = x.speedMps > 0.5
                           ? std::fmod(std::atan2(m.velocityE, m.velocityN) / kDeg + 360.0, 360.0)
                           : std::nan("");
        t.fixes.push_back(x);
    }
    return t;
}

// The djmd track's first sample; nullopt when there is none, with `err` set
// when it couldn't be read.
std::optional<Bytes> firstSample(const std::string& path, std::string& err,
                                 bool* djiFile = nullptr) {
    Mp4 mp4;
    if (!mp4.open(path))
        return std::nullopt;
    const bool dji = mp4.djmd >= 0 && mp4.tag("encoder").rfind("DJI", 0) == 0;
    if (djiFile)
        *djiFile = dji;
    if (!dji)
        return std::nullopt;
    std::vector<Bytes> s;
    if (!mp4.samples(1, s, err) || s.empty())
        return std::nullopt;
    return std::move(s.front());
}

// readImu / readGps answer only "none": say why when it was a failed read,
// not a clip without the track.
void logUnread(const std::string& path, const char* what, const std::string& err) {
    if (!err.empty())
        orbiscore::Warn("[camera] %s: no %s: %s\n", path.c_str(), what, err.c_str());
}

} // namespace

CameraReader::Result DjiReader::read(const std::vector<orbiscore::InsvStreamInfo>& streams,
                                     ClipMetadata& out, std::string& err) const {
    bool dji = false;
    std::string readErr;
    const auto first = firstSample(out.path, readErr, &dji);
    if (!dji)
        return Result::NotMine;
    if (!first) {
        err = readErr.empty() ? "a DJI file without metadata in its djmd track" : readErr;
        return Result::Failed;
    }
    const orbiscore::DjiModel* model = nullptr;
    bool known = false;
    const auto meta = clipMeta(*first, model, known, out.path);
    if (!meta) {
        err = "the first sample of the DJI metadata has no clip metadata";
        return Result::Failed;
    }
    if (streams.size() != 2) {
        err = "a DJI file with " + std::to_string(streams.size()) +
              " lens streams; a 360 clip has two";
        return Result::Failed;
    }
    out.maker = "DJI";
    out.model = model->name[0] ? model->name : meta->productName;
    out.firmware = meta->firmware;
    out.serial = meta->productSerial;
    out.projection = Projection::DualFisheye;
    if (out.lensWidth == out.lensHeight)
        out.captureMode = model->captureMode(out.lensWidth);
    // A product we haven't measured opens on the Avata 360's values (clipMeta
    // logs which schema read it); a measured one at a lens size none of its
    // modes is, on the values of its other modes. Both said by the app.
    out.untestedModel = !known;
    if (!out.untestedModel && out.captureMode.empty()) {
        out.untestedMode = LensSizeMode(out.lensWidth, out.lensHeight);
        orbiscore::Warn("[camera] %s: no %s mode at %s in the table; its values taken from "
                        "the measured modes, untested\n",
                        out.path.c_str(), out.model.c_str(), out.untestedMode.c_str());
    }

    // The master lens is lens 0, wherever its stream is.
    const int master = model->masterTrack, slave = 1 - model->masterTrack;
    if (meta->calibrated) {
        out.lenses = {lens(meta->master, 0, {out.path, master}),
                      lens(meta->slave, 1, {out.path, slave})};
        for (int i = 0; i < 2; ++i)
            out.lenses[i].mask.clearDeg.assign(model->mask[i].begin(), model->mask[i].end());
        out.calibrated = true;
        if (meta->slot != orbiscore::DjiSlot::NativeRefineFar)
            orbiscore::Warn("[camera] %s: no %s calibration; stitching with the %s one\n",
                            out.path.c_str(),
                            orbiscore::DjiSlotName(orbiscore::DjiSlot::NativeRefineFar),
                            orbiscore::DjiSlotName(meta->slot));
        const bool wholeScale =
            std::abs(meta->master.width / out.lensWidth -
                     std::round(meta->master.width / out.lensWidth)) <= 1e-6;
        const bool knownScale =
            out.lensWidth == out.lensHeight && model->scaledFromFrame(out.lensWidth);
        if (meta->master.width != meta->master.height || (!wholeScale && !knownScale))
            orbiscore::Warn("[camera] %s: the calibration's %gx%g frame isn't the %dx%d "
                            "stream's at a whole scale; taken as the whole frame scaled\n",
                            out.path.c_str(), meta->master.width, meta->master.height,
                            out.lensWidth, out.lensHeight);
    } else {
        out.lenses.resize(2);
        out.lenses[0].source = {out.path, master};
        out.lenses[1].source = {out.path, slave};
        orbiscore::Warn("[camera] %s: no lens calibration in its metadata\n",
                        out.path.c_str());
    }
    out.mountYawDeg = model->mountDeg[0];
    out.mountPitchDeg = model->mountDeg[1];
    out.mountRollDeg = model->mountDeg[2];
    // No lens profile in the file: the bare lens's field of view is ours.
    out.bareLens = orbiscore::LensProfile{"bare", {0, 0, 0, 0, 0, 0}, model->fovDeg};

    if (meta->hasColorMode) {
        out.colorProfile = orbiscore::DjiColorModeName(meta->colorMode);
        if (out.colorProfile.empty())
            out.colorProfile = "colour mode " + std::to_string(meta->colorMode);
        out.logProfile = orbiscore::DjiLogProfile(meta->colorMode);
    }
    out.rollingShutterMs = orbiscore::DjiReadoutSec(*meta) * 1e3;

    const fs::path self(out.path);
    const std::optional<std::string> held = orbiscore::ReadDjiHeldName(out.path);
    out.proxyPath = sibling(self, self.stem().string(), ".LRF");
    if (out.proxyPath.empty() && held)
        out.proxyPath = sibling(self, fs::path(*held).stem().string(), ".LRF");
    // The subtitle file the camera writes beside the take; nothing reads it
    // (the .OSV holds the same facts).
    std::string srt = sibling(self, self.stem().string(), ".SRT");
    if (srt.empty() && held)
        srt = sibling(self, fs::path(*held).stem().string(), ".SRT");
    if (!srt.empty())
        out.sideFiles.push_back(srt);
    // One clip, one file; the proxy holds both lenses side by side, the
    // first lens track on the left (docs/formats/dji-360.md).
    Part part{out.path, {}, 0, streams[0].durationUs, {}};
    for (const Lens& l : out.lenses) {
        part.lenses.push_back(l.source);
        if (!out.proxyPath.empty())
            part.proxyLenses.push_back({out.proxyPath, 0, {l.source.stream == 0 ? 0.0 : 0.5, 0.0, 0.5, 1.0}});
    }
    out.parts = {std::move(part)};
    out.recordedLocal = held ? nameTime(*held) : std::string();
    if (out.recordedLocal.empty())
        out.recordedLocal = nameTime(self.filename().string());

    const auto metaFrames = frames(out, err);
    if (!metaFrames)
        return Result::Failed;
    const std::vector<orbiscore::DjiFrameMeta>& all = *metaFrames;
    // The motion: the camera's fused attitude (DjiReader::readImu), at its
    // rate over the clip.
    size_t samples = 0;
    for (const orbiscore::DjiFrameMeta& m : all)
        samples += m.attitude.size();
    if (samples >= 2 && all.size() >= 2 && all.back().timestampUs > all.front().timestampUs) {
        out.hasMotion = true;
        out.imuRateHz = static_cast<double>(samples) * 1e6 /
                        (static_cast<double>(all.back().timestampUs - all.front().timestampUs) +
                         1e6 / std::max(out.fps, 1.0));
    }
    // The GPS facts the Media information panel lists.
    const orbiscore::GpsTrack gps = gpsTrack(all, meta->clipTimestampUs);
    out.gpsRecords = out.gpsFixes = static_cast<int64_t>(gps.fixes.size());
    if (gps.fixes.size() >= 2) {
        const double sec =
            static_cast<double>(gps.fixes.back().timeMs - gps.fixes.front().timeMs) / 1000.0;
        out.gpsTrackSec = sec;
        if (sec > 0)
            out.gpsRateHz = static_cast<double>(gps.fixes.size() - 1) / sec;
    }
    return Result::Read;
}

std::optional<orbiscore::ImuTrack> DjiReader::readImu(const ClipMetadata& clip,
                                                  const ReadProgress&) const {
    std::string err;
    const auto first = firstSample(clip.path, err);
    if (!first) {
        logUnread(clip.path, "motion", err);
        return std::nullopt;
    }
    const orbiscore::DjiModel* model = nullptr;
    bool known = false;
    const auto meta = clipMeta(*first, model, known, clip.path);
    if (!meta)
        return std::nullopt;
    const auto all = frames(clip, err);
    if (!all) {
        logUnread(clip.path, "motion", err);
        return std::nullopt;
    }
    return orbiscore::MakeDjiAttitudeTrack(*all, *meta, *model, clip.fps);
}

std::optional<orbiscore::GpsTrack> DjiReader::readGps(const ClipMetadata& clip) const {
    std::string err;
    const auto first = firstSample(clip.path, err);
    if (!first) {
        logUnread(clip.path, "GPS", err);
        return std::nullopt;
    }
    const orbiscore::DjiModel* model = nullptr;
    bool known = false;
    const auto meta = clipMeta(*first, model, known, clip.path);
    if (!meta)
        return std::nullopt;
    const auto all = frames(clip, err);
    if (!all) {
        logUnread(clip.path, "GPS", err);
        return std::nullopt;
    }
    orbiscore::GpsTrack t = gpsTrack(*all, meta->clipTimestampUs);
    if (t.fixes.empty())
        return std::nullopt;
    return t;
}

std::optional<Thumbnail> DjiReader::readThumbnail(const std::string& path) const {
    Mp4 mp4;
    if (!mp4.open(path) || mp4.djmd < 0)
        return std::nullopt;
    for (unsigned i = 0; i < mp4.fmt->nb_streams; ++i) {
        const AVStream* st = mp4.fmt->streams[i];
        if (!(st->disposition & AV_DISPOSITION_ATTACHED_PIC) || st->attached_pic.size <= 0)
            continue;
        const char* codec = avcodec_get_name(st->codecpar->codec_id);
        const Bytes pic(st->attached_pic.data, st->attached_pic.data + st->attached_pic.size);
        orbiscore::Image rgb;
        std::string err;
        if (!orbiscore::DecodeStillPicture(pic, codec, 1024, rgb, err)) {
            orbiscore::Warn("[camera] the cover picture of %s doesn't decode: %s\n",
                            path.c_str(), err.c_str());
            return std::nullopt;
        }
        // An already reframed view, not the sphere.
        Thumbnail t = ThumbnailFromRgb(rgb);
        t.flat = true;
        return t;
    }
    return std::nullopt;
}

std::optional<std::string> DjiReader::clipFileFor(const std::string& path) const {
    const fs::path p(path);
    // The proxy; the .SRT isn't a file the app opens.
    if (lower(p.extension().string()) != ".lrf")
        return std::nullopt;
    std::string stem = p.stem().string();
    if (const auto held = orbiscore::ReadDjiHeldName(path))
        stem = fs::path(*held).stem().string();
    if (stem.compare(0, 4, "DJI_") != 0)
        return std::nullopt;
    const std::string osv = sibling(p, stem, ".OSV");
    return osv.empty() ? (p.parent_path() / (stem + ".OSV")).string() : osv;
}

} // namespace camera

namespace camera {

nlohmann::ordered_json DjiReader::report(const ClipMetadata*, const std::vector<std::string>& files) const {
    using ojson = nlohmann::ordered_json;
    // Where DJI's djmd messages keep the serials and the position
    // (docs/formats/dji-360.md): the product's (1.1.5) and the camera's
    // (2.2.3), the GPS (3.4.4) and the altitudes (3.2.11, 3.4.5).
    const std::vector<report::ProtobufMask> masks = {
        {{1, 1, 5}, report::ProtobufMask::Serial},
        {{2, 2, 3}, report::ProtobufMask::Serial},
        {{3, 4, 4}, report::ProtobufMask::Position},
        {{3, 2, 11}, report::ProtobufMask::Altitude},
        {{3, 4, 5}, report::ProtobufMask::Altitude},
    };
    std::vector<std::string> serials;
    ojson perFile = ojson::array();
    for (const std::string& f : files) {
        ojson fj = {{"file", report::FileName(f)}};
        Mp4 mp4;
        if (!mp4.open(f)) {
            fj["error"] = "can't open";
        } else {
            fj["encoder"] = mp4.tag("encoder");
            std::vector<Bytes> s;
            std::string err;
            if (mp4.djmd < 0)
                fj["djmd"] = "no djmd track";
            else if (!mp4.samples(2, s, err) || s.empty())
                fj["djmd"] = err.empty() ? "no samples" : err;
            else {
                fj["product"] = orbiscore::DjiProductName(s.front());
                // The first sample holds the clip's and the stream's
                // messages and the first frame's; the second, a frame's alone.
                fj["first_sample"] = report::ProtobufJson(s.front(), masks, &serials);
                if (s.size() > 1)
                    fj["second_sample"] = report::ProtobufJson(s[1], masks, &serials);
            }
        }
        perFile.push_back(std::move(fj));
    }
    return {{"files", std::move(perFile)}, {"serials", serials}};
}

} // namespace camera
