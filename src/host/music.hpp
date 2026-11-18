#pragma once

#include <cstdint>
#include <vector>

namespace music {

// Driver entries: play the track at ROM address track (it starts 5 updates later); stop the music.
void start(uint32_t track);
void stop();
// One 50 Hz update: the YM2612 register list to apply, false when there is none.
bool update(std::vector<uint8_t> &list);

} // namespace music
