#pragma once

#include <QtGlobal>

#include <optional>
#include <string_view>

// The range another app hands over with a clip on the command line
// (`orbis-reframe --in 12.345 --out 40.5 clip.insv`): it becomes the opened
// clip's trim. The times count from the first frame of the file named, which
// may be a later part of a split recording, or another file of a take; the
// clip is the whole recording.

namespace openrange {

struct Asked {
    std::optional<qint64> inMs; // from the named file's first frame
    std::optional<qint64> outMs;
    bool any() const { return inMs || outMs; }
};

// Seconds as a decimal with '.', whatever the locale ("12.345", "40", "-2.5"),
// rounded to the ms; nullopt for anything else.
std::optional<qint64> parseSeconds(std::string_view text);

struct Placed {
    // The trim, in the clip's source ms: [0, clipMs] when the whole clip
    // opens.
    qint64 inMs = 0;
    qint64 outMs = 0;
    // An edge asked for outside the clip, moved to the end it was past.
    bool inMoved = false;
    bool outMoved = false;
    // The whole clip opens: the out point given isn't after the in point
    // (`reversed`), or once moved into the clip nothing is left between them.
    bool whole = false;
    bool reversed = false;
};

// `asked` in the clip's source ms, for a file starting `fileStartMs` into a
// clip `clipMs` long. An edge not asked for is the clip's own.
Placed place(const Asked &asked, qint64 fileStartMs, qint64 clipMs);

} // namespace openrange
