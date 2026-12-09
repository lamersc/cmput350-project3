#pragma once

namespace Dash {

// Codex: player forms used by the mode portals
enum Mode { Runner, Flying, SpikeBall };

struct ModeComponent {
    Mode mode = Mode::Runner;
};

}  // namespace Dash
