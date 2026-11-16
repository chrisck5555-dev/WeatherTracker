#include "FrameLog.h"

#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <algorithm>

#include "AppLog.h"

namespace FrameLog {

namespace {

struct Run {
    QElapsedTimer clock;
    QList<qint64> times;            // ms since start, one per frame
};

bool enabled()
{
    static const bool on = qEnvironmentVariableIntValue("WT_MOTION_LOG") == 1;
    return on;
}

QHash<QString, Run> &runs()
{
    static QHash<QString, Run> r;
    return r;
}

} // namespace

void start(const char *name)
{
    if (!enabled())
        return;
    Run &r = runs()[name];
    r.times.clear();
    r.clock.start();
}

void frame(const char *name)
{
    if (!enabled())
        return;
    auto it = runs().find(name);
    if (it != runs().end() && it->clock.isValid())
        it->times << it->clock.elapsed();
}

void stop(const char *name)
{
    if (!enabled())
        return;
    auto it = runs().find(name);
    if (it == runs().end() || it->times.size() < 2)
        return;
    QList<qint64> gaps;
    for (int i = 1; i < it->times.size(); ++i)
        gaps << it->times[i] - it->times[i - 1];
    QList<qint64> sorted = gaps;
    std::sort(sorted.begin(), sorted.end());
    const qint64 usual = sorted[sorted.size() / 2];
    const qint64 longest = sorted.last();
    const auto uneven = std::count_if(gaps.begin(), gaps.end(),
                                      [usual](qint64 g) { return g > usual * 3 / 2; });
    AppLog::write(QString("Motion %1: %2 frames, usual gap %3 ms, longest %4 ms, %5 uneven, "
                          "first frame after %6 ms")
                      .arg(name).arg(it->times.size()).arg(usual).arg(longest).arg(uneven)
                      .arg(it->times.first()));
    runs().erase(it);
}

} // namespace FrameLog
