#pragma once
#include <cstdint>

class Mode;

enum class ModeId : uint8_t { Menu, Visual, Focus, TaskLog, Settings, Count };

namespace app {
void go(ModeId id);
Mode& mode(ModeId id);
}  // namespace app
