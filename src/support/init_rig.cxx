#include "rig_lookup.h"
// ----------------------------------------------------------------------------
// Copyright (C) 2014-2011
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

#include "support.h"

void TRACED(init_xcvr)

	if (rig_name_is_model(selrig->name_, "rig_TT550")) return;

	XCVR_STATE localA, localB;
	{
		guard_lock state(&mutex_xcvr_state, "init VFO snapshot");
		localA = vfoA;
		localB = vfoB;
	}

	if (rig_name_is_model(xcvr_name, "rig_FT817") ||
		rig_name_is_model(xcvr_name, "rig_FT818ND") ||
		rig_name_is_model(xcvr_name, "rig_FT857D") ||
		rig_name_is_model(xcvr_name, "rig_FT897D") ) {

		// transceiver should be on VFO A before starting flrig
		selrig->selectB();
		localB.freq = selrig->get_vfoB();
		FreqDispB->value(localB.freq);
		localB.imode = selrig->get_modeB();

		selrig->selectA();
		localA.freq = selrig->get_vfoA();
		FreqDispA->value(localA.freq);
		localA.imode = selrig->get_modeA();

		{
			guard_lock state(&mutex_xcvr_state, "init VFO readback");
			vfoA = localA;
			vfoB = localB;
		}
		updateBandwidthControl();
		set_Mode_BW_control((void *)0);

		highlight_vfo(NULL);

		return;
	} // Yaesu FT817, FT817ND, FT818ND, FT857D, FT897D transceivers

	if (rig_name_is_model(xcvr_name, "rig_FT817BB")) {
		if (selrig->get_vfoAorB() == onA) {
			selrig->selectB();
			localB.freq = selrig->get_vfoB();
			FreqDispB->value(localB.freq);
			localB.imode = selrig->get_modeB();

			selrig->selectA();
			localA.freq = selrig->get_vfoA();
			FreqDispA->value(localA.freq);
			localA.imode = selrig->get_modeA();
			{
				guard_lock state(&mutex_xcvr_state, "init VFO readback");
				vfoA = localA;
				vfoB = localB;
			}
			updateBandwidthControl();
		} else {
			selrig->selectA();
			localA.freq = selrig->get_vfoA();
			FreqDispA->value(localA.freq);
			localA.imode = selrig->get_modeA();

			selrig->selectB();
			localB.freq = selrig->get_vfoB();
			FreqDispB->value(localB.freq);
			localB.imode = selrig->get_modeB();
			{
				guard_lock state(&mutex_xcvr_state, "init VFO readback");
				vfoA = localA;
				vfoB = localB;
			}
			updateBandwidthControl();
		}

		set_Mode_BW_control((void *)0);

		highlight_vfo(NULL);

		return;
	} // FT817BB transceiver

	if (!progStatus.use_rig_data) {

		localB.freq = progStatus.freq_B;
		localB.imode = progStatus.imode_B;
		localB.iBW = progStatus.iBW_B;

		if (localB.iBW == -1)
			localB.iBW = selrig->def_bandwidth(localB.imode);

		selrig->selectB();

		selrig->set_modeB(localB.imode);
		selrig->set_bwB(localB.iBW);
		selrig->set_vfoB(localB.freq);
		FreqDispB->value(localB.freq);

		update_progress(progress->value() + 4);
		if (cat_ground_stop_active()) {
			return;
		}

		trace(2, "init_xcvr() vfoB ", localB.summary(*selrig).c_str());

		localA.freq = progStatus.freq_A;
		localA.imode = progStatus.imode_A;
		localA.iBW = progStatus.iBW_A;

		if (localA.iBW == -1)
			localA.iBW = selrig->def_bandwidth(localA.imode);

		selrig->selectA();

		selrig->set_modeA(localA.imode);
		selrig->set_bwA(localA.iBW);
		selrig->set_vfoA(localA.freq);
		FreqDispA->value( localA.freq );

		update_progress(progress->value() + 4);
		if (cat_ground_stop_active()) {
			return;
		}

		{
			guard_lock state(&mutex_xcvr_state, "init VFO state");
			vfoA = localA;
			vfoB = localB;
			vfo = &vfoA;
		}
		updateBandwidthControl();
		highlight_vfo((void *)0);

		trace(2, "init_xcvr() vfoA ", localA.summary(*selrig).c_str());

	} else {

		// Capture VFOA mode and bandwidth, since it will be lost in VFO switch
		if (rig_name_is_model(selrig->name_, "rig_FT891")) {
			selrig->selectA();
			localA.freq = selrig->get_vfoA();
			update_progress(progress->value() + 4);
			if (cat_ground_stop_active()) {
				return;
			}
			localA.imode = selrig->get_modeA();

			update_progress(progress->value() + 4);
			if (cat_ground_stop_active()) {
				return;
			}

			localA.iBW = selrig->get_bwA();
			update_progress(progress->value() + 4);
			if (cat_ground_stop_active()) {
				return;
			}
			FreqDispA->value(localA.freq);
			trace(2, "A: ", localA.summary(*selrig).c_str());

			selrig->selectB();			// third select call
			localB.freq = selrig->get_vfoB();
			update_progress(progress->value() + 4);
			if (cat_ground_stop_active()) {
				return;
			}
			localB.imode = selrig->get_modeB();

			update_progress(progress->value() + 4);
			if (cat_ground_stop_active()) {
				return;
			}

			localB.iBW = selrig->get_bwB();
			update_progress(progress->value() + 4);
			if (cat_ground_stop_active()) {
				return;
			}
			FreqDispB->value(localB.freq);
			trace(2, "B: ", localB.summary(*selrig).c_str());

			// Restore radio VFOA mode, then freq and bandwidth
			selrig->selectA();			// fourth select call
			{
				guard_lock state(&mutex_xcvr_state, "init FT891 state");
				vfoA = localA;
				vfoB = localB;
			}
			yaesu891UpdateA(&localA);
			{
				guard_lock state(&mutex_xcvr_state, "init FT891 readback");
				localA.freq = vfoA.freq;
				localA.imode = vfoA.imode;
				localA.iBW = vfoA.iBW;
			}
		} else {
			localB = xcvr_vfoB;
			localA = xcvr_vfoA;
			FreqDispB->value(localB.freq);
			FreqDispA->value(localA.freq);
		}


		{
			guard_lock state(&mutex_xcvr_state, "init VFO state");
			vfoA = localA;
			vfoB = localB;
			vfo = &vfoA;
		}
		selrig->set_modeA(localA.imode);
		selrig->set_bwA(localA.iBW);
		set_Mode_BW_control((void *)0);

		update_progress(progress->value() + 4);
		if (cat_ground_stop_active()) {
			return;
		}

		updateBandwidthControl();

		update_progress(progress->value() + 4);
		if (cat_ground_stop_active()) {
			return;
		}

		highlight_vfo((void *)0);
	}

	selrig->set_split(0);		// initialization set split call
}

void TRACED(init_generic_rig)

	if (progStatus.CIV > 0)
		selrig->adjustCIV(progStatus.CIV);

	if (selrig->has_getvfoAorB) {

		selrig->get_vfoAorB();

//		int ret = selrig->get_vfoAorB();
//		int retry = 10;
//		while (ret == -1 && retry--) {
//			MilliSleep(50);
//			ret = selrig->get_vfoAorB();
//		}
//		if (ret == -1) ret = 0;
//		selrig->inuse = ret;

		rig_startup_data();
		if (cat_ground_stop_active()) {
			return;
		}
		if (progStatus.use_rig_data) {
			guard_lock state(&mutex_xcvr_state, "startup VFO state");
			vfoA = xcvr_vfoA;
			vfoB = xcvr_vfoB;
		}

		{
			guard_lock state(&mutex_xcvr_state, "startup VFO pointer");
			vfo = selrig->inuse == onB ? &vfoB : &vfoA;
		}
	}
	else {
		rig_startup_data();
		if (cat_ground_stop_active()) {
			return;
		}
		if (progStatus.use_rig_data) {
			guard_lock state(&mutex_xcvr_state, "startup VFO state");
			vfoA = xcvr_vfoA;
			vfoB = xcvr_vfoB;
		}
	}
	init_xcvr();
	if (cat_ground_stop_active()) {
		return;
	}

	int modeA, modeB;
	{
		guard_lock state(&mutex_xcvr_state, "startup mode snapshot");
		modeA = vfoA.imode;
		modeB = vfoB.imode;
	}

	progStatus.compON = xcvr_vfoA.compON;
	progStatus.compression = xcvr_vfoA.compression;
	if (selrig->has_compression)
		update_compression(NULL);

//	vfo = &vfoA;

	rigmodes_.clear();
	opMODE->clear();
	if (selrig->has_mode_control) {
		for (size_t i = 0; i < selrig->modes_.size(); i++) {
			rigmodes_.push_back(selrig->modes_.at(i));
			opMODE->add(selrig->modes_.at(i).c_str());
		}
		opMODE->activate();
		opMODE->index(progStatus.imode_A);
	} else {
		opMODE->add(" ");
		opMODE->index(0);
		opMODE->deactivate();
	}

	if (rig_name_is_model(xcvr_name, "rig_KX3") ||
		rig_name_is_model(xcvr_name, "rig_K4")) {
		opBW->hide();
		opBW_A->show();
		opBW_B->show();
		if (progStatus.iBW_A < 1) progStatus.iBW_A = selrig->def_bandwidth(modeA);
		if (progStatus.iBW_B < 1) progStatus.iBW_B = selrig->def_bandwidth(modeB);
		{
			guard_lock state(&mutex_xcvr_state, "startup bandwidth state");
			vfoA.iBW = progStatus.iBW_A;
			vfoB.iBW = progStatus.iBW_B;
		}
		opBW_A->index(selrig->bwA = progStatus.iBW_A);
		opBW_B->index(selrig->bwB = progStatus.iBW_B);
		opBW_A->redraw();
		opBW_B->redraw();
	}
	else if (selrig->has_bandwidth_control) {
		opBW->clear();
		opBW->show();
		try {
			for (size_t i = 0; i < selrig->bandwidths_.size(); i++) {
				opBW->add(selrig->bandwidths_.at(i).c_str());
			}
		} catch (const std::exception& e) {
			LOG_ERROR("%s", e.what());
		}
		opBW->activate();
		if (progStatus.iBW_A == -1) progStatus.iBW_A = selrig->def_bandwidth(modeA);
		if (progStatus.iBW_B == -1) progStatus.iBW_B = selrig->def_bandwidth(modeB);
		opBW->index(progStatus.iBW_A);
	} else {
		opBW->add(" ");
		opBW->index(0);
		opBW->deactivate();
	}
}
