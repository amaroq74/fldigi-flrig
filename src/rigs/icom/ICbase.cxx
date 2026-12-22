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

#include <iostream>

#include "icom/ICbase.h"
#include "debug.h"
#include "icons.h"
#include "tod_clock.h"
#include "trace.h"
#include "status.h"
#include "threads.h"
#include "socket_io.h"
#include "serial.h"
#include "rig_support.h"

#include "xmlrpc_rig.h"

pthread_mutex_t command_mutex = PTHREAD_MUTEX_INITIALIZER;

//=============================================================================

// Accept only complete, address-qualified legacy Transceive broadcasts.
static bool civ_broadcast_frame(const std::string& bytes, size_t start,
	size_t end, unsigned char address)
{
	if (end - start < 6 || bytes[start + 2] != '\x00' ||
		static_cast<unsigned char>(bytes[start + 3]) != address) {
		return false;
	}
	const size_t payload = end - start - 5;
	if (bytes[start + 4] == '\x00') {
		if (payload != 4 && payload != 5) {
			return false;
		}
		for (size_t i = start + 5; i < end; ++i) {
			const unsigned char b = bytes[i];
			if ((b >> 4) > 9 || (b & 0x0f) > 9) {
				return false;
			}
		}
		return true;
	}
	if (bytes[start + 4] != '\x01' ||
		(payload != 1 && payload != 2)) {
		return false;
	}
	const unsigned char mode = bytes[start + 5];
	if (mode > 8 && mode != 0x17 && mode != 0x22) {
		return false;
	}
	return payload == 1 ||
		(bytes[start + 6] >= 1 && bytes[start + 6] <= 3);
}

// Keep the scan position across reads within a transaction. An incomplete
// frame is reconsidered when more bytes arrive, but complete frames are
// reported only once. A new preamble resynchronizes damaged traffic.
void RIG_ICOM::log_civ_broadcasts(const std::string& bytes, size_t& pos)
{
	while (pos < bytes.size()) {
		size_t start = bytes.find("\xFE\xFE", pos);
		if (start == std::string::npos) {
			pos = bytes.size();
			if (bytes.back() == '\xFE') {
				--pos;
			}
			return;
		}
		pos = start;
		if (bytes.size() - start < 3) {
			return;
		}
		if (bytes[start + 2] == '\xFE') {
			++pos;
			continue;
		}
		const size_t end = bytes.find('\xFD', start + 2);
		const size_t next = bytes.find("\xFE\xFE", start + 2);
		if (next != std::string::npos &&
			(end == std::string::npos || next < end)) {
			pos = next;
			continue;
		}
		if (end == std::string::npos) {
			return;
		}
		if (civ_broadcast_frame(bytes, start, end, CIV)) {
			const std::string frame = bytes.substr(start, end - start + 1);
			LOG_WARN("CI-V Transceive broadcast (%s): %s",
				bytes[start + 4] == 0 ? "frequency" : "mode",
				str2hex(frame.c_str(), frame.length()));
			cat_ground_stop_transceive(str2hex(frame.c_str(), frame.length()));
		}
		pos = end + 1;
	}
}

void RIG_ICOM::adjustCIV(uchar adr)
{
	CIV = adr;
	pre_to[2] = ok[3] = bad[3] = pre_fm[3] = CIV;
}

void RIG_ICOM::checkresponse()
{
	if (!progStatus.use_tcpip && !RigSerial->IsOpen())
		return;

	if (!RigSerial->IsOpen()) return;

	if (replystr.rfind(ok) != std::string::npos)
		return;

	std::string s1 = str2hex(cmd.c_str(), cmd.length());
	std::string s2 = str2hex(replystr.c_str(), replystr.length());
	LOG_ERROR("\nsent  %s\nreply %s", s1.c_str(), s2.c_str());
}

bool RIG_ICOM::sendICcommand(std::string cmd, int nbr)
{
	if (cat_ground_stop_active()) {
		return false;
	}
	guard_lock reply_lock(&mutex_replystr);

	if (progStatus.xmlrpc_rig) {
		respstr = xml_cat_string(cmd);
		size_t broadcast_pos = 0;
		log_civ_broadcasts(respstr, broadcast_pos);
		if (cat_ground_stop_active()) {
			return false;
		}
//std::cout << "respstr: " << str2hex(respstr.c_str(), respstr.length()) << std::endl;
		return respstr.length();
	}

	int ret = sendCommand(cmd);
	size_t broadcast_pos = 0;
	log_civ_broadcasts(respstr, broadcast_pos);
	if (cat_ground_stop_active()) {
		return false;
	}

	if (!progStatus.use_tcpip && !RigSerial->IsOpen())
		return false;

	if (!RigSerial->IsOpen()) return false;

	if (ret < nbr) {
		LOG_ERROR("Expected %d received %d", nbr, ret);
		return false;
	}

	if (ret > nbr) respstr.erase(0, ret - nbr);

// look for preamble at beginning
	if (respstr.rfind(pre_fm) == std::string::npos)  {
		LOG_ERROR("preamble: %s not in %s", pre_fm.c_str(), cmd.c_str());
		replystr.clear();
		return false;
	}

// look for postamble
	if (respstr.rfind(post) == std::string::npos) {
		LOG_ERROR("postample: %s not at end of %s", post.c_str(), cmd.c_str());
		replystr.clear();
		return false;
	}
	replystr = respstr;
	return true;
}

#include <fstream>

void RIG_ICOM::ICtrace(std::string cmd, std::string hexstr) 
{
	std::string s1 = str2hex(hexstr.c_str(), hexstr.length());
	rig_trace(2, cmd.c_str(), s1.c_str());
}

bool RIG_ICOM::waitFOR(size_t n, const char *sz, ullint timeout)
{
	return waitFOR_impl(n, sz, timeout, false);
}

// Classify accumulated traffic at the transaction deadline. Echoes and
// complete unrelated frames are not themselves malformed responses.
static civ_result civ_deadline_result(const std::string& bytes,
	const std::string& expected)
{
	bool malformed = false;
	for (size_t i = 0; i < bytes.size();) {
		if (bytes[i] == '\xFC') {
			return civ_result::collision;
		}
		if (bytes.compare(i, 2, "\xFE\xFE") != 0) {
			malformed = true;
			++i;
			continue;
		}
		size_t end = bytes.find('\xFD', i + 2);
		size_t next = bytes.find("\xFE\xFE", i + 2);
		if (next != std::string::npos &&
			(end == std::string::npos || next < end)) {
			malformed = true;
			i = next;
			continue;
		}
		if (end == std::string::npos || end - i < 5) {
			malformed = true;
			break;
		}
		if (bytes.compare(i, expected.size(), expected) == 0) {
			malformed = true;
		}
		i = end + 1;
	}
	return malformed ? civ_result::malformed : civ_result::timeout;
}

bool RIG_ICOM::waitFOR_impl(size_t /*n*/, const char *sz, ullint timeout,
	bool emergency)
{
	last_civ_result = civ_result::not_attempted;
	const bool protected_icom = cat_ptt_ground_stop_supported();
	if (cat_ground_stop_active() && !emergency) {
		return false;
	}

	static char sztemp[200];
	memset(sztemp, 0, 200);
	std::string check = "1234";
	std::string eor   = "\xFD";
	std::string bad;

	// This code creates the preamble of the response from the preamble of the command
	// by swapping the controller / radio addresses.
	check[0] = cmd[0];
	check[1] = cmd[1];
	check[2] = cmd[3];
	check[3] = cmd[2];
	bad = check + "\xFA\xFD";

	replystr.clear();

	if (progStatus.xmlrpc_rig) {
		replystr = xml_cat_string(cmd);
		size_t broadcast_pos = 0;
		log_civ_broadcasts(replystr, broadcast_pos);
		if (cat_ground_stop_active() && !emergency) {
			return false;
		}
		// Remote XML-RPC retains its legacy opaque response semantics.
		last_civ_result = replystr.empty() ? civ_result::timeout :
			(replystr.find(bad) != std::string::npos ?
			 civ_result::nak : civ_result::not_attempted);
		report_cat_outcome(cat_outcome::unclassified, sz, 0,
			replystr.size());
		return replystr.length();
	}

	ullint tstart = 0;
	ullint tout = 0;
	size_t pcheck = 0;
	size_t peor = 0;

	if(!progStatus.use_tcpip && !RigSerial->IsOpen()) {
		last_civ_result = civ_result::io_error;
		report_cat_outcome(cat_outcome::transport_closed, sz, 0, 0);
		LOG_DEBUG("TEST %s", sz);
		if (protected_icom) cat_ground_stop_fault(sz);
		return false;
	}
	   if (progStatus.use_tcpip) {
		send_to_remote(cmd);
	   }
	   else {
   		RigSerial->FlushBuffer();
	  	RigSerial->WriteBuffer(cmd.c_str(), cmd.length());
	   }

	tstart = zmsec();
	tout = tstart + timeout;
	pcheck = std::string::npos;
	peor = std::string::npos;

	std::string tempstr;
	size_t broadcast_pos = 0;

	// Direct serial reads contain raw bytes. Remove only an exact,
	// complete, leading command echo, independent of read boundaries.
	bool echo_pending = !progStatus.use_tcpip &&
		cmd.size() >= 6 && cmd.compare(0, 2, "\xFE\xFE") == 0 &&
		cmd[2] != '\x00' && cmd[2] != cmd[3] &&
		cmd.find('\xFD') == cmd.size() - 1;

	while ( zmsec() < tout ) {
		tempstr.clear();
		if (progStatus.use_tcpip) {
			read_from_remote(tempstr);
		}
		else {
			RigSerial->ReadAvailable(tempstr);
		}
		replystr.append(tempstr);

		if (echo_pending) {
			const size_t count = replystr.size() < cmd.size() ?
				replystr.size() : cmd.size();
			if (replystr.compare(0, count, cmd, 0, count) != 0) {
				echo_pending = false;
			} else if (replystr.size() >= cmd.size()) {
				replystr.erase(0, cmd.size());
				broadcast_pos = 0;
				echo_pending = false;
				LOG_DEBUG("%s: removed CI-V command echo (%u bytes)",
					sz, static_cast<unsigned int>(cmd.size()));
			}
		}

		log_civ_broadcasts(replystr, broadcast_pos);
		if (cat_ground_stop_active() && !emergency) {
			return false;
		}

		if (replystr.rfind(bad) != std::string::npos) {
			last_civ_result = civ_result::nak;
			report_cat_outcome(cat_outcome::rejection, sz,
				zmsec() - tstart, replystr.size());
			LOG_ERROR("%s: BAD response (NAK); %s", sz,
				str2hex(replystr.c_str(), replystr.length()));
			// A valid rejection proves the radio answered. Only PTT
			// transactions require protective action on rejection.
			const bool ptt_command = cmd.size() >= 7 &&
				cmd[4] == '\x1c' && cmd[5] == '\x00';
			if (protected_icom && ptt_command && !emergency) {
				cat_ground_stop_fault(sz);
			}
			return false;
		}
		pcheck = replystr.rfind(check);
		peor = replystr.rfind(eor);

		if ((pcheck != std::string::npos) && 
			(peor != std::string::npos) &&
			(peor > pcheck) ) {
			LOG_DEBUG("%s: read %d bytes in %d msec, %s", 
					sz,
					static_cast<int>(replystr.size()),
					(int)(zmsec() - tstart), 
					str2hex(replystr.c_str(), replystr.length()));
			last_civ_result = civ_result::ok;
			report_cat_outcome(cat_outcome::response_candidate, sz,
				zmsec() - tstart, replystr.size());
			return true;
		}
		// Only the transaction loop waits for serial data. Drain more
		// queued bytes immediately; yield on empty reads or I/O errors.
		// Retain the existing TCP/IP polling interval.
		if (progStatus.use_tcpip || tempstr.empty())
			MilliSleep(1);
	}

	last_civ_result = civ_deadline_result(replystr, check);
	report_cat_outcome(last_civ_result == civ_result::collision ?
		cat_outcome::collision : replystr.empty() ? cat_outcome::timeout :
		cat_outcome::incomplete, sz, zmsec() - tstart, replystr.size());
	const char *reason = last_civ_result == civ_result::collision ?
		"collision" : last_civ_result == civ_result::malformed ?
		"malformed" : "timeout";
	if (protected_icom) cat_ground_stop_fault(sz);
	LOG_ERROR("%s: FAILED (%s) in %d msec; %s",
			sz, reason,
			(int)(zmsec() - tstart),
			str2hex(replystr.c_str(), replystr.length()));
	return false;
}

// Called only with mutex_xio held by the protective shutdown handler.
// Bypass the latch only for these explicit OFF and status transactions.
bool RIG_ICOM::emergency_unkey()
{
	if (!cat_ground_stop_active() || !cat_ptt_ground_stop_supported()) {
		return false;
	}
	const std::string status = pre_fm + std::string("\x1c\x00\x00\xfd", 4);
	for (int attempt = 0; attempt < 2; ++attempt) {
		cmd = pre_to + std::string("\x1c\x00\x00", 3) + post;
		waitFOR_impl(6, "emergency PTT OFF", 500, true);
		// Even a missing ACK does not prove that OFF failed.
		cmd = pre_to + std::string("\x1c\x00", 2) + post;
		if (waitFOR_impl(8, "emergency verify RX", 500, true) &&
			replystr.find(status) != std::string::npos) {
			ptt_ = 0;
			return true;
		}
	}
	return false;
}

void RIG_ICOM::set_PTT_control(int val)
{
	if (cat_ground_stop_active()) {
		return;
	}
	if (!cat_ptt_ground_stop_supported()) {
		cmd = pre_to;
		cmd.append("\x1c\x00", 2);
		cmd += static_cast<unsigned char>(val);
		cmd.append(post);
		waitFB("set ptt");
		set_trace(5, name_.c_str(),
			" S: ", str2hex(cmd.c_str(), cmd.length()),
			" R: ", str2hex(replystr.c_str(), replystr.length()));
		ptt_ = val;
		return;
	}

	if (cat_ground_stop_active()) {
		LOG_ERROR("GROUND STOP: Icom PTT command inhibited");
		return;
	}
	// An unconfirmed ON may have keyed the radio. Arm before sending.
	if (val) {
		cat_ground_stop_arm_tx();
	}
	cmd = pre_to;
	cmd += '\x1c';
	cmd += '\x00';
	cmd += (unsigned char) val;
	cmd.append(post);
	const bool received = waitFB("set ptt");
	set_trace(5, name_.c_str(),
		" S: ", str2hex(cmd.c_str(), cmd.length()),
		" R: ", str2hex(replystr.c_str(), replystr.length()));
	isett("set PTT");
	// waitFOR accepts a framed response, so validate the actual ACK.
	const std::string ack = pre_fm + std::string("\xFB\xFD", 2);
	if (!received || replystr.find(ack) == std::string::npos) {
		cat_ground_stop_fault("Icom PTT ACK missing/invalid");
		return;
	}
	// Do not claim RX until a separate state query verifies OFF.
	if (!val) {
		if (get_PTT() == 0 && !cat_ground_stop_active()) {
			cat_ground_stop_disarm_tx();
		} else {
			cat_ground_stop_fault("Icom PTT-OFF not confirmed");
		}
	} else {
		ptt_ = 1;
	}
}

int RIG_ICOM::get_PTT()
{
	if (!cat_ptt_ground_stop_supported()) {
		cmd = pre_to;
		cmd.append("\x1c\x00", 2);
		cmd.append(post);
		std::string resp = pre_fm;
		resp.append("\x1c\x00", 2);
		const bool received = waitFOR(8, "get PTT");
		get_trace(5, name_.c_str(),
			" S: ", str2hex(cmd.c_str(), cmd.length()),
			" R: ", str2hex(replystr.c_str(), replystr.length()));
		if (received) {
			size_t p = replystr.rfind(resp);
			if (p != std::string::npos && p + 6 < replystr.size()) {
				ptt_ = static_cast<unsigned char>(replystr[p + 6]);
			}
		}
		return ptt_;
	}

	if (cat_ground_stop_active()) {
		return 1; // Unknown physical state; conservative, not verified.
	}
	cmd = pre_to;
	cmd += '\x1c'; cmd += '\x00';
	std::string resp = pre_fm;
	resp += '\x1c'; resp += '\x00';
	cmd.append(post);
	const bool ret = waitFOR(8, "get PTT");
	get_trace(5, name_.c_str(),
		" S: ", str2hex(cmd.c_str(), cmd.length()),
		" R: ", str2hex(replystr.c_str(), replystr.length()));
	igett("");
	if (ret) {
		size_t p = replystr.rfind(resp);
		if (p != std::string::npos &&
			p + 7 < replystr.size() &&
			replystr[p + 7] == '\xFD' &&
			(replystr[p + 6] == 0 || replystr[p + 6] == 1)) {
			ptt_ = static_cast<unsigned char>(replystr[p + 6]);
			return ptt_;
		}
		cat_ground_stop_fault("Icom invalid PTT status response");
	}
	return cat_ground_stop_active() ? 1 : ptt_;
}


// waitFB - This function sends the command in the 'cmd' member string (via 'waitFOR'),
//          specifying the number of bytes in the expected resposne.  'waitFOR' already
//          knows the construction of the response message so this seems superfluous.
bool RIG_ICOM::waitFB(const char *sz, ullint timeout)
{
#if SERIAL_DEBUG
fprintf(serlog, "waitFB\n");
#endif
	return waitFOR(6, sz, timeout);
}

// exchange & equalize are available in these Icom xcvrs
// 718 706MKIIG 746 746PRO 756 756PRO 756PROII 756PROIII
// 910 7000 7100 7200 7300 7410 7600 7700 7800 9100

// 5/04/18 dhf

void RIG_ICOM::swapAB()
{
	cmd = pre_to;
	cmd += 0x07; cmd += 0xB0;
	ICtrace("A<>B", cmd);
	cmd.append(post);
	int fil = filB;
	filB = filA;
	filA = fil;
	waitFB("A<>B");
	ICtrace("A<>B", replystr);
}

void RIG_ICOM::A2B()
{
	cmd = pre_to;
	cmd += 0x07; cmd += 0xA0;
	ICtrace("A2B", cmd);
	cmd.append(post);
	if (inuse == onB) filA = filB;
	else      filB = filA;
	waitFB("Equalize vfos");
	ICtrace("A2B", replystr);
}

void RIG_ICOM::tune_rig(int how)
{
	cmd = pre_to;
	cmd.append("\x1c\x01");
	switch (how) {
		default:
		case 0:
			cmd += '\x00';
			break;
		case 1:
			cmd += '\x01';
			break;
		case 2:
			cmd += '\x02';
			break;
	}
	cmd.append( post );
	waitFB("tune rig");
	ICtrace("tune rig", replystr);
}

int RIG_ICOM::get_tune()
{
	std::string resp;
	std::string cstr = "\x1C\x01";
	cmd.assign(pre_to).append(cstr).append(post);
	resp.assign(pre_fm).append(cstr);
	int val = tune_;
	if (waitFOR(8, "get TUNE")) {
		size_t p = replystr.rfind(resp);
		if (p != std::string::npos)
			val = replystr[p + 6];
		tune_ = val;
	}
	return tune_;
}

std::string RIG_ICOM::hexstr(std::string s)
{
	return str2hex(s.c_str(), s.length());
}

