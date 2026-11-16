#pragma once

#include <QString>

// M16's check: with WT_MOTION_LOG=1 set, each animation writes its frame gaps to the app
// log when it ends: how many frames, the usual and the longest gap, how many gaps were over
// 1.5 times the usual one, and how long the first frame took. Without it, nothing is done.
namespace FrameLog {

void start(const char *name);      // the click, or the moment the animation starts
void frame(const char *name);      // each frame drawn
void stop(const char *name);       // writes the line

} // namespace FrameLog
