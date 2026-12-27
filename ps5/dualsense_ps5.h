// reEye: between ps5/input_ps5.cpp, which owns the controllers, and ps5/dualsense_ps5.cpp, which drives what is
// special about a DualSense. Every call is made under the input driver's lock except the ones in ge_dualsense.h.
#pragma once

#include <cstdint>

namespace reeye::ds {

// a controller came on (handle: libScePad's) or went off
void Attach(int port, int user, int handle);
void Detach(int port);

// Once per read of a controller. pad: libScePad's state. l2, r2: the pulls, as the game is to see them.
void Update(int port, const uint8_t* pad, uint8_t& l2, uint8_t& r2);

// The game's own rumble. True: the haptics play it. False: it is for the motors.
bool Rumble(int port, uint8_t strong, uint8_t weak);

}  // namespace reeye::ds
