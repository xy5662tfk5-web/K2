#pragma once
// Which of the K2000's ROMs a file is, whatever its name.
#include <cstdint>
#include <string>
#include <vector>

#include "k2/machine.h"

namespace k2::app {

inline constexpr const char* kRomNames[] = {"eng_hi", "eng_lo", "eng387_hi", "eng387_lo", "su_hi", "su_lo", "lcd_font", "pcm1h", "pcm1l",
                                            "pcm2h", "pcm2l", "pcm3h", "pcm3l", "pcm4h", "pcm4l", "fx"};
const char* romName(const std::vector<uint8_t>& file);  // by size and content; null: none of them
// Where it goes in the set for that OS, "1.0C" or "3.87C"; null: not in that set.
std::vector<uint8_t>* romSlot(Roms& roms, const std::string& name, const std::string& os = "1.0C");
// v1.0C has its programs in the engine ROMs; its K2000s left the setup ROMs' sockets empty.
bool romNeeded(const std::string& name, const std::string& os);
void emptySockets(Roms& roms);  // unless both setup ROMs are there

}  // namespace k2::app
