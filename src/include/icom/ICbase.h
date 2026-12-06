// ----------------------------------------------------------------------------
// Copyright (C) 2014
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

#ifndef _ICbase_H
#define _ICbase_H

#include "tod_clock.h"
#include "rigbase.h"
#include "debug.h"
#include "status.h"

// set/get tracing
#define isett(s) set_trace(2, s, str2hex(cmd.c_str(), cmd.length()));
#define igett(s) get_trace(2, s, str2hex(replystr.c_str(), replystr.length()));

enum class civ_result {
	not_attempted, ok, nak, timeout, collision, malformed, io_error
};

class RIG_ICOM : public rigbase {
protected:
	civ_result last_civ_result = civ_result::not_attempted;
	bool waitFOR_impl(size_t n, const char *sz, ullint timeout,
		bool emergency);
	void log_civ_broadcasts(const std::string& bytes, size_t& pos);
	int    waited;
	const char *_mode_type;
public:
	RIG_ICOM() {
		CIV = 0x56;
		pre_to = "\xFE\xFE\x56\xE0";
		pre_fm = "\xFE\xFE\xE0\x56";
		post = "\xFD";
		ok = "\xFE\xFE\xE0\x56\xFB\xFD";
		bad = "\xFE\xFE\xE0\x56\xFA\xFD";
		ICOMrig = true;
	}
	virtual ~RIG_ICOM() {}
	// Opt-in: only backends with validated CI-V PTT semantics.
	virtual bool cat_ptt_ground_stop_supported() const { return false; }
	virtual void set_PTT_control(int val);
	virtual int get_PTT();
	virtual bool emergency_unkey();
	void checkresponse();
	bool sendICcommand(std::string str, int nbr);
	bool  waitFB(const char *sz, ullint timeout = 500);
	bool  waitFOR(size_t n, const char *sz, ullint timeout = 500);
	void adjustCIV(uchar adr);

	virtual void swapAB();
	virtual void A2B();

	void ICtrace(std::string cmd, std::string hexstr);

	virtual int get_modetype(int n) {
		return _mode_type[n];
	}

	virtual void tune_rig(int how);
	virtual int  get_tune();

	virtual std::string hexstr(std::string s);

};

#endif
