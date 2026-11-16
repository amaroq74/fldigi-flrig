// XCVR_STATE: copyable transceiver operating-state value.
#ifndef XCVR_STATE_H
#define XCVR_STATE_H

#include <string>

class rigbase;

// The source codes formerly declared in rigbase.h.
enum {UI, XML, SRVR, RIG};

struct XCVR_STATE {
	unsigned long long freq;
	int  imode;
	int  iBW;
	int  bw_val;
	int  FilterInner;
	int  FilterOuter;
	int  filter;
	int  src;

	int		split;
	double	power_control;
	int		volume_control;
	int		attenuator;
	int		preamp;
	int		if_shift;
	int		shift_val;
	int		auto_notch;
	int		notch;
	int		notch_val;
	int		noise;
	int		nb_level;
	int		nr;
	int		nr_val;
	int		mic_gain;
	int		rf_gain;
	int		agc_level;
	int		squelch;
	int		compression;
	int		compON;

	XCVR_STATE() {
		freq = 0;
		imode = 0;
		iBW = 0;
		FilterInner = 0;
		FilterOuter = 0;
		filter = 0;
		src = UI;

		split = 0;
		power_control = 0;
		volume_control = 0;
		attenuator = 0;
		preamp = 0;
		if_shift = 0;
		shift_val = 0;
		auto_notch = 0;
		notch = 0;
		notch_val = 0;
		noise = 0;
		nb_level = 0;
		nr = 0;
		nr_val = 0;
		mic_gain = 0;
		rf_gain = 0;
		agc_level = 0;
		squelch = 0;
		compression = 0;
		compON = 0;
		bw_val = 0;
	}
	XCVR_STATE(unsigned long long a, int b, int c, int d)
		: XCVR_STATE()
	{
		freq = a;
		imode = b;
		iBW = c;
		src = d;
	}
//	bool equals(XCVR_STATE alt) {
//		if (freq != alt.freq) return false;
//		if (iBW != alt.iBW) return false;
//		if (imode != alt.imode) return false;
//		return true;
//	}
	std::string summary(rigbase& rig) const;
	std::string dump(rigbase& rig) const;
};

#endif // XCVR_STATE_H
