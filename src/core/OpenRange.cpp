#include "OpenRange.h"

#include <algorithm>
#include <charconv>
#include <cmath>

namespace openrange {

std::optional<qint64> parseSeconds(std::string_view text)
{
    // std::from_chars ignores the C library's locale, so a decimal comma
    // there doesn't turn "12.345" into 12.
    double seconds = 0.0;
    const char *end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, seconds, std::chars_format::fixed);
    // Beyond a few decades a time is no recording's, and its ms wouldn't fit.
    if (text.empty() || ec != std::errc() || ptr != end || !std::isfinite(seconds) ||
        std::fabs(seconds) > 1e9)
        return std::nullopt;
    return std::llround(seconds * 1000.0);
}

Placed place(const Asked &asked, qint64 fileStartMs, qint64 clipMs)
{
    Placed whole;
    whole.outMs = clipMs;
    whole.whole = true;
    if (asked.inMs && asked.outMs && *asked.outMs <= *asked.inMs) {
        whole.reversed = true;
        return whole;
    }
    const qint64 askedIn = asked.inMs ? fileStartMs + *asked.inMs : 0;
    const qint64 askedOut = asked.outMs ? fileStartMs + *asked.outMs : clipMs;
    Placed p;
    p.inMs = std::clamp<qint64>(askedIn, 0, clipMs);
    p.outMs = std::clamp<qint64>(askedOut, 0, clipMs);
    p.inMoved = p.inMs != askedIn;
    p.outMoved = p.outMs != askedOut;
    // Both past the same end: nothing of the clip is left between them.
    return p.outMs > p.inMs ? p : whole;
}

} // namespace openrange
