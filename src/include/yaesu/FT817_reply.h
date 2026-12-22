// ----------------------------------------------------------------------------
// Copyright (C) 2021
//              David Freese, W1HKJ
//
// This file is part of flrig.
//
// flrig is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 3 of the License, or
// (at your option) any later version.
//
// flrig is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
// ----------------------------------------------------------------------------

#ifndef FT817_REPLY_H
#define FT817_REPLY_H

#include <cstddef>
#include <string>

// The CAT 0x03 reply is four packed BCD bytes (10 Hz units)
// followed by one mode byte.  Do not commit either cached value
// until the complete reply has been validated.
template <std::size_t N>
inline bool ft817_decode_vfo(const std::string &reply,
	const int (&mode_values)[N], unsigned long long &frequency, int &mode)
{
	if (reply.size() != 5) return false;

	unsigned long long f = 0;
	for (std::size_t i = 0; i < 4; i++) {
		unsigned char b = static_cast<unsigned char>(reply[i]);
		unsigned int hi = b >> 4;
		unsigned int lo = b & 0x0F;
		if (hi > 9 || lo > 9) return false;
		f = 100 * f + 10 * hi + lo;
	}

	unsigned char m = static_cast<unsigned char>(reply[4]);
	// WFM (0x06) is reported by the radio but cannot be set with
	// command 0x07.  Use the existing FM mode index, not a new
	// selectable mode.  Other mode bytes must match exactly.
	if (m == 0x06) m = 0x08;
	for (std::size_t i = 0; i < N; i++) {
		if (mode_values[i] == m) {
			frequency = f * 10;
			mode = static_cast<int>(i);
			return true;
		}
	}
	return false;
}

#endif
