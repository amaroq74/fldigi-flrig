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

#include <math.h>
#include <string>
#include <iostream>
#include <fstream>

#include <FL/Fl.H>

#include "rig.h"
#include "support.h"
#include "tci_io.h"
#include "tci_io.h"
#include "util.h"
#include "debug.h"
#include "status.h"
#include "rigbase.h"
#include "rig_io.h"
#include "icons.h"
#include "tod_clock.h"

#include "socket_io.h"
#include "xmlrpc_rig.h"

extern bool test;

const char *nuline = "\n";

static int iBaudRates[] = { 300, 600, 1200, 2400, 4800, 9600,
	19200, 38400, 57600, 115200, 230400, 460800 };
const char *szBaudRates[] = { "300", "600", "1200", "2400", "4800", "9600",
	"19200", "38400", "57600", "115200", "230400", "460800", NULL };

int BaudRate(int n)
{
	if (n > (int)sizeof(iBaudRates)) return 1200;
	return (iBaudRates[n]);
}


bool startXcvrSerial()
{
	if (progStatus.xcvr_serial_port == "NONE" ||
		progStatus.xcvr_serial_port == "xml_client") {
		return true;
	}

	debug::level_e level = debug::level;
	debug::level = debug::DEBUG_LEVEL;

	bypass_serial_thread_loop = true;
// setup commands for serial port

	RigSerial->Device(progStatus.xcvr_serial_port);
	RigSerial->Baud(BaudRate(progStatus.serial_baudrate));
	RigSerial->Stopbits(progStatus.stopbits);
	RigSerial->Retries(progStatus.serial_retries);
	RigSerial->Timeout(progStatus.serial_timeout);
	RigSerial->RTSptt(progStatus.serial_rtsptt);
	RigSerial->DTRptt(progStatus.serial_dtrptt);
	RigSerial->RTSCTS(progStatus.serial_rtscts);
	RigSerial->RTS(progStatus.serial_rtsplus);
	RigSerial->DTR(progStatus.serial_dtrplus);

	if (!RigSerial->OpenPort()) {
		LOG_ERROR("Cannot access %s", progStatus.xcvr_serial_port.c_str());
		return false;
	} else {
		LOG_DEBUG("\n\
Serial port:\n\
    Port     : %s\n\
    Baud     : %d\n\
    Stopbits : %d\n\
    Retries  : %d\n\
    Timeout  : %d\n\
    Loop     : %d\n\
    RTSCTS   : %d\n\
    CATptt   : %d\n\
    RTSptt   : %d\n\
    DTRptt   : %d\n\
    RTS+     : %d\n\
    DTR+     : %d\n",
			progStatus.xcvr_serial_port.c_str(),
			progStatus.serial_baudrate,
			progStatus.stopbits,
			progStatus.serial_retries,
			progStatus.serial_timeout,
			progStatus.serloop_timing,
			progStatus.serial_rtscts,
			progStatus.serial_catptt,
			progStatus.serial_rtsptt,
			progStatus.serial_dtrptt,
			progStatus.serial_rtsplus,
			progStatus.serial_dtrplus );
	}

	RigSerial->FlushBuffer();

	debug::level = level;

	return true;
}

bool startAuxSerial()
{
	AuxSerial->Device(progStatus.aux_serial_port);
	AuxSerial->Baud(BaudRate(progStatus.serial_baudrate));
	AuxSerial->Stopbits(progStatus.stopbits);
	AuxSerial->Retries(progStatus.serial_retries);
	AuxSerial->Timeout(progStatus.serial_timeout);

	if (!AuxSerial->OpenPort()) {
		LOG_ERROR("Cannot access %s", progStatus.aux_serial_port.c_str());
		return false;
	}
	return true;
}

bool startSepSerial()
{
	SepSerial->Device(progStatus.sep_serial_port);
	SepSerial->Baud(BaudRate(progStatus.serial_baudrate));

	SepSerial->RTSCTS(false);
	SepSerial->RTS(progStatus.sep_rtsplus);
	SepSerial->RTSptt(progStatus.sep_rtsptt);

	SepSerial->DTR(progStatus.sep_dtrplus);
	SepSerial->DTRptt(progStatus.sep_dtrptt);

	if (!SepSerial->OpenPort()) {
		LOG_ERROR("Cannot access %s", progStatus.sep_serial_port.c_str());
		return false;
	}
	return true;
}

// TODO: Review for thread safety.  
//  Tried adding mutex, but deadlocks startup
// progress dialog:
// guard_lock reply_lock(&mutex_replystr); 
//
void assignReplyStr(std::string val)
{
	selrig->replystr = val;
}

std::string respstr;
#define RXBUFFSIZE 100

int readn = 0;

// Direct serial transaction collector.  Positive reads may extend the
// initial deadline by the configured inter-byte timeout.  Neither the
// transport nor a fixed number of empty reads determines completion.
static int read_serial_response(std::string &response, int count,
		const std::string &req1, const std::string &req2, int timeout,
		bool stop_at_count, const std::string &civ_cmd = "")
{
	response.clear();
	if (!RigSerial->IsOpen())
		return 0;

	const int gap = progStatus.serial_timeout > 0 ?
		progStatus.serial_timeout : 1;
	const int wait = timeout > gap ? timeout : gap;
	ullint deadline = zmsec() + wait;
	// A continuously active input must not extend this transaction
	// indefinitely.  Bound the extension by the former 100-read budget.
	const ullint limit = deadline + 100ULL * gap;
	bool check_echo = !civ_cmd.empty();
	std::string chunk;

	do {
		chunk.clear();
		int n = RigSerial->ReadAvailable(chunk);
		if (n > 0) {
			response.append(chunk, 0, n);
			ullint next = zmsec() + gap;
			if (next > deadline)
				deadline = next < limit ? next : limit;
			// Only raw CI-V transactions have a known command echo.
			// Compare the entire command, even when it is fragmented.
			if (check_echo && response.size() >= civ_cmd.size()) {
				if (response.compare(0, civ_cmd.size(), civ_cmd) == 0)
					response.erase(0, civ_cmd.size());
				check_echo = false;
			}
		}

		if (!civ_cmd.empty()) {
			// A CI-V payload can contain an ASCII semicolon.
			if (response.size() >= 6 && response.back() == '\xfd' &&
				response.find("\xfe\xfe") != std::string::npos)
				break;
		} else {
			if ((!req1.empty() && response.find(req1) != std::string::npos) ||
				(!req2.empty() && response.find(req2) != std::string::npos))
				break;
			if (stop_at_count && static_cast<int>(response.size()) >= count)
				break;
		}

		if (n <= 0)
			MilliSleep(1);
	} while (zmsec() < deadline);

	return static_cast<int>(response.size());
}

int readResponse(std::string req1, std::string req2)
{
	respstr.clear();
	if (readn == 0) return 0;

	int numread = 0;
	if (!progStatus.use_tcpip) {
		// Retain a 100 msec minimum command response window.  The
		// old direct path repeated blocking reads up to 100 times.
		numread = read_serial_response(respstr, readn, req1, req2,
			100, req1.empty() && req2.empty());
	} else {
		// Preserve the legacy network response processing.
		std::string tempstr;
		int loop = 100;
		do {
			tempstr.clear();
			int numtemp = read_from_remote(tempstr);
			if (numtemp) {
				numread += numtemp;
				respstr.append(tempstr);
			}
			if (!req1.empty() && tempstr.find(req1) != std::string::npos) break;
			if (!req2.empty() && tempstr.find(req2) != std::string::npos) break;
			if (req1.empty() && req2.empty() && (numread >= readn)) break;

			MilliSleep(1);

		} while (--loop > 0);
	}

	std::cout << ztime() << " " << __func__ << " " << numread
		<< " : " << str2hex(respstr.c_str(), respstr.length()) << std::endl;
	LOG_DEBUG("rsp:%3d, %s", numread, str2hex(respstr.c_str(), respstr.length()));
	return numread;
}

int sendCommand (std::string s, int nread, int wait)
{
	int numwrite = (int)s.size();

	// TODO: Review for thread safety
	//
	// Clear command before sending, to keep the logs sensical.  Otherwise it looks like 
	// reply was from this command, when it really was from a previous command.
	assignReplyStr("");

	if (progStatus.xmlrpc_rig) {
		if (nread == 0) {
			xml_cmd_string(s);
			return 0;
		} else {
			respstr = xml_cat_string(s);
			return respstr.length();
		}
	}

	if (tci_running()) {
		tci_send(s);
		return 0;
	}

	if (progStatus.use_tcpip) {
		readn = nread;
		readResponse();
		send_to_remote(s);
		int timeout = 
			progStatus.tcpip_ping_delay + nread * 2;
		while (timeout > 0) {
			if (timeout > 10) MilliSleep(10);
			else MilliSleep(timeout);
			timeout -= 10;
			Fl::awake();
		}
		if (nread == 0) return 0;
		readn = nread;
		return readResponse();
	}

	if (RigSerial->IsOpen() == false) {
		LOG_DEBUG("Serial Port not open, cmd:%3d, %s",
			(int)s.length(), str2hex(s.data(), s.length()));
		return 0;
	}

	LOG_DEBUG("cmd:%3d, %s", (int)s.length(), str2hex(s.data(), s.length()));

//std::cout << ztime() << " [" << wait << "] " << __func__ << " " << str2hex(s.data(), s.length()) << std::endl;

	RigSerial->FlushBuffer();
	RigSerial->WriteBuffer(s.c_str(), numwrite);
//std::cout << ztime() << " flushed / wrote " << std::endl;

	int timeout = wait;
	while (timeout > 0) {
		if (timeout > 10) MilliSleep(10);
		else MilliSleep(timeout);
		timeout -= 10;
		Fl::awake();
	}
//std::cout << ztime() << " send done" << std::endl;
	if (nread == 0) return 0;

	readn = nread;
	return readResponse();
}

static int waitcount = 0;
static bool timeout_alert = false;
static char sztimeout_alert[200];

static void show_timeout(void *)
{
	fl_alert2("%s", sztimeout_alert);
}

bool waitCommand(
				std::string command,
				int nread,
				std::string info,
				int msec,
				char term,
				int how,
				int level )
{
	guard_lock reply_lock(&mutex_replystr);

	int numwrite = (int)command.length();
	if (nread == 0)
		LOG_DEBUG("cmd:%3d, %s", numwrite, how == ASC ? command.c_str() : str2hex(command.data(), numwrite));

	if (progStatus.xmlrpc_rig) {
		respstr = xml_cat_string(command);
		return respstr.length();
	}

	if (progStatus.use_tcpip) {
		send_to_remote(command);
		if (nread == 0) return 0;
	} else {
		if (RigSerial->IsOpen() == false) {
			LOG_DEBUG("cmd: %s", how == ASC ? command.c_str() : str2hex(command.data(), command.length()));
			waitcount = 0;
			return 0;
		}

		RigSerial->FlushBuffer();
//		replystr.clear();

		RigSerial->WriteBuffer(command.c_str(), numwrite);
		if (nread == 0) {
			waitcount = 0;
			return 0;
		}
	}

	ullint tod_start = zmsec();

// minimimum time to wait for a response
	int timeout = (int)((nread * 2)*11000.0/RigSerial->Baud()
		+ progStatus.use_tcpip ? progStatus.tcpip_ping_delay : 0);
	while (timeout > 0) {
		if (timeout > 10) MilliSleep(10);
		else MilliSleep(timeout);
		timeout -= 10;
		Fl::awake();
	}
// additional wait for xcvr processing
	std::string returned = "";
	static char sztemp[100];
	int waited = 0;
	while (waited < msec) {
		readn = nread;
		if (!progStatus.use_tcpip) {
			read_serial_response(respstr, nread, std::string(1, term),
				"", msec, true);
			returned = respstr;
		} else if (readResponse())
			returned.append(respstr);
		if (	((int)returned.length() >= nread) || 
				(returned.find(term) != std::string::npos) ) {
			assignReplyStr(returned);
			waited = zmsec() - tod_start;
			snprintf(sztemp, sizeof(sztemp), "%s rcvd in %d msec", info.c_str(), waited);
			showresp(level, how, sztemp, command, returned);
			waitcount = 0;
			RigSerial->failed(-1);
			return true;
		}
		if (!progStatus.use_tcpip)
			break;
		waited += 10;
		MilliSleep(10);
		Fl::awake();
	}
	waitcount++;
	assignReplyStr(returned);
	waited = zmsec() - tod_start;
	snprintf(sztemp, sizeof(sztemp), "%s TIMED OUT in %d ms", command.c_str(), waited);
	showresp(ERR, how, sztemp, command, returned);
	if (waitcount > 4 && !timeout_alert) {
		timeout_alert = true;
		snprintf(sztimeout_alert, sizeof(sztimeout_alert), 
			"Serial i/o failure\n%s TIMED OUT in %d ms",
			command.c_str(), waited);
			RigSerial->failed(1);
			Fl::awake(show_timeout);
	}
	return false;
}

int waitResponse(int timeout, const std::string &command)
{
	int n = 0;

	if (!progStatus.xmlrpc_rig && !progStatus.use_tcpip && !RigSerial->IsOpen()) {
		respstr.clear();
		return 0;
	}

	readn = 1;
	if (!progStatus.use_tcpip && !progStatus.xmlrpc_rig) {
		// Raw UI and XML-RPC server commands carry their framing.
		// For an unframed binary query retain the entire response
		// within the extended response window.
		const bool civ = command.size() >= 6 &&
			command.compare(0, 2, "\xfe\xfe") == 0 &&
			command.back() == '\xfd';
		bool ascii = !command.empty();
		for (unsigned char c : command) {
			if (c != '\r' && c != '\n' && (c < 0x20 || c > 0x7e)) {
				ascii = false;
				break;
			}
		}
		std::string term;
		if (!civ && ascii) {
			if (command.back() == ';' || command.back() == '\r')
				term.assign(1, command.back());
			else if (command.size() >= 2 &&
				command.compare(command.size() - 2, 2, "\r\n") == 0)
				term = "\r\n";
		}
		const int minimum = civ || term.empty() ? 250 : 100;
		const int wait = timeout > minimum ? timeout : minimum;
		n = read_serial_response(respstr, 0, term, "", wait, false,
			civ ? command : "");
		LOG_DEBUG("rsp:%3d, %s", n, str2hex(respstr.c_str(), respstr.length()));
		return n;
	}

	MilliSleep(10);
	if (!(n = readResponse(";", "\xFD"))) {
		while (timeout > 0) {
			if (timeout > 10) MilliSleep(10);
			else MilliSleep(timeout);
			timeout -= 10;
			Fl::awake();
		}
	}
	return n;
}

void showresp(int level, int how, std::string s, std::string tx, std::string rx) 
{
	time_t now;
	time(&now);
	struct tm *local = localtime(&now);
	char sztm[20];
	strftime(sztm, sizeof(sztm), "%H:%M:%S", local);

	std::string s1 = how == HEX ? str2hex(tx.c_str(), tx.length()) : tx;
	std::string s2 = how == HEX ? str2hex(rx.c_str(), rx.length()) : rx;
	if (how == ASC) {
		size_t p;
		while((p = s1.find('\r')) != std::string::npos)
			s1.replace(p, 1, "<cr>");
		while((p = s1.find('\n')) != std::string::npos)
			s1.replace(p, 1, "<lf>");
		while((p = s2.find('\r')) != std::string::npos)
			s2.replace(p, 1, "<cr>");
		while((p = s2.find('\n')) != std::string::npos)
			s2.replace(p, 1, "<lf>");
	}

	switch (level) {
	case QUIET:
		SLOG_QUIET("%s: %10s\ncmd %s\nans %s", sztm, s.c_str(), s1.c_str(), s2.c_str());
		break;
	case ERR:
		SLOG_ERROR("%s: %10s\ncmd %s\nans %s", sztm, s.c_str(), s1.c_str(), s2.c_str());
		break;
	case INFO:
		SLOG_INFO("%s: %10s\ncmd %s\nans %s", sztm, s.c_str(), s1.c_str(), s2.c_str());
		break;
	case DEBUG:
		SLOG_DEBUG("%s: %10s\ncmd %s\nans %s", sztm, s.c_str(), s1.c_str(), s2.c_str());
		break;
	case WARN:
	default:
		SLOG_WARN("%s: %10s\ncmd %s\nans %s", sztm, s.c_str(), s1.c_str(), s2.c_str());
		break;
	}
}

std::string to_hex(std::string fm)
{
	static std::string to;
	to.clear();
	char szHEX[8];
	for (size_t n = 0; n < fm.length(); n++) {
		snprintf(szHEX, sizeof(szHEX), "x%02X ", (fm[n] & 0xFF));
		to.append(szHEX);
	}
	to.erase(to.length() - 1);
	return to;
}

std::string fm_hex(std::string fm)
{
	static std::string to;
	to.clear();

	if (fm.find("x") != std::string::npos) {
		size_t p = 0;
		unsigned int val;
		while (( p = fm.find("x", p)) != std::string::npos) {
			sscanf(&fm[p+1], "%X", &val);
			to += (unsigned char) val;
			p += 3;
		}
	}
	return to;
}

