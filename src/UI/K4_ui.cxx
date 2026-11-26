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

#include <stdlib.h>
#include <iostream>
#include <fstream>

#include <vector>
#include <queue>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <pthread.h>

#include "support.h"
#include "debug.h"
#include "gettext.h"
#include "rig_io.h"
#include "dialogs.h"
#include "rigbase.h"
#include "ptt.h"

#include "K4_ui.h"

extern std::queue<XCVR_STATE> queA;
extern std::queue<XCVR_STATE> queB;

void read_K4_vfo()
{
	unsigned long long freq = selrig->get_vfoA();
	bool changed;
	{
		guard_lock state(&mutex_xcvr_state, "Elecraft frequency A");
		changed = (freq != vfoA.freq);
		if (changed) {
			vfoA.freq = freq;
			vfo = &vfoA;
		}
	}
	if (changed) {
		Fl::awake(setFreqDispA);
	}
	freq = selrig->get_vfoB();
	{
		guard_lock state(&mutex_xcvr_state, "Elecraft frequency B");
		changed = (freq != vfoB.freq);
		if (changed) {
			vfoB.freq = freq;
		}
	}
	if (changed) {
		Fl::awake(setFreqDispB);
	}
}

void read_K4_mode()
{
	int nu_mode = selrig->get_modeA();
	bool changed;
	{
		guard_lock state(&mutex_xcvr_state, "Elecraft mode A");
		changed = (nu_mode != vfoA.imode);
		if (changed) {
			vfoA.imode = vfo->imode = nu_mode;
		}
	}
	if (changed) {
		int bw = selrig->adjust_bandwidth(nu_mode);
		{
			guard_lock state(&mutex_xcvr_state, "Elecraft mode bandwidth");
			vfo->iBW = bw;
		}
		selrig->set_bwA(bw);
		Fl::awake(set_Mode_BW_control);
		Fl::awake(updateBandwidthControl);
	}
	nu_mode = selrig->get_modeB();
	{
		guard_lock state(&mutex_xcvr_state, "Elecraft mode B");
		if (nu_mode != vfoB.imode) {
			vfoB.imode = nu_mode;
		}
	}
}

void read_K4_bw()
{
	int nu_BW = selrig->get_bwA();
	bool changed;
	{
		guard_lock state(&mutex_xcvr_state, "Elecraft bandwidth A");
		changed = (nu_BW != vfoA.iBW);
		if (changed) {
			vfoA.iBW = vfo->iBW = nu_BW;
		}
	}
	if (changed) {
		Fl::awake(setBWControl);
	}
	nu_BW = selrig->get_bwB();
	{
		guard_lock state(&mutex_xcvr_state, "Elecraft bandwidth B");
		if (nu_BW != vfoB.iBW) {
			vfoB.iBW = nu_BW;
		}
	}
}


void K4_set_split(int val)
{
	guard_lock serial_lock(&mutex_xio);
	selrig->set_split(val);
}

void K4_A2B()
{
	guard_lock serial_lock(&mutex_xio);
	XCVR_STATE cached;
	{
		guard_lock state(&mutex_xcvr_state, "Elecraft copy A to B");
		vfoB = vfoA;
		cached = vfoB;
	}
	selrig->set_vfoB(cached.freq);
	selrig->set_bwB(cached.iBW);
	selrig->set_modeB(cached.imode);
	FreqDispB->value(cached.freq);
}

void cb_K4_swapAB()
{
	guard_lock serial_lock(&mutex_xio);

	XCVR_STATE nuA, nuB;
	{
		guard_lock state(&mutex_xcvr_state, "Elecraft swap cached state");
		nuB = vfoA;
		nuA = vfoB;
		vfoA = nuA;
		vfoB = nuB;
	}

	selrig->set_vfoB(nuB.freq);
	selrig->set_bwB(nuB.iBW);
	selrig->set_modeB(nuB.imode);
	FreqDispB->value(nuB.freq);

	selrig->set_vfoA(nuA.freq);
	selrig->set_bwA(nuA.iBW);
	selrig->set_modeA(nuA.imode);

	opBW->index(nuA.iBW);
	opMODE->index(nuA.imode);
	FreqDispA->value(nuA.freq);

	{
		guard_lock state(&mutex_xcvr_state, "Elecraft swap VFO pointer");
		vfo = &vfoA;
	}
}
