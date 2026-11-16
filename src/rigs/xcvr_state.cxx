#include "xcvr_state.h"
#include "rigbase.h"
#include "debug.h"

#include <cstdio>
#include <exception>
#include <sstream>
#include <vector>

std::string XCVR_STATE::summary(rigbase& rig) const
{
	const XCVR_STATE& data = *this;
	rigbase *selrig = &rig;
	try {
		std::stringstream str;

		str << data.freq;
		str << ", " << selrig->modes_.at(data.imode);
		if (selrig->has_dsp_controls) {
			std::vector<std::string>& dsplo = selrig->lotable(data.imode);
			std::vector<std::string>& dsphi = selrig->hitable(data.imode);
			if (data.iBW > 256) {
				str << ", " << dsplo.at(data.iBW & 0x7F);
				str << ", " << dsphi.at((data.iBW >> 8) & 0x7F);
			}
		} else {
			std::vector<std::string>& bwt = selrig->bwtable(data.imode);
			str << ", " << bwt.at(data.iBW);
		}
		str << std::endl;
		return str.str();

	} catch (const std::exception& e) {
		LOG_ERROR("%s", e.what());
	}
	return "";
}


std::string XCVR_STATE::dump(rigbase& rig) const
{
	const XCVR_STATE& data = *this;
	rigbase *selrig = &rig;
	std::string prstr;
	char str[1024];

	try {
		std::vector<std::string>& bwt = selrig->bwtable(data.imode);
		std::vector<std::string>& dsplo = selrig->lotable(data.imode);
		std::vector<std::string>& dsphi = selrig->hitable(data.imode);

		str[0] = 0;
		prstr.clear();
		snprintf(
			str, sizeof(str), "\
Data Source: %s\n\
  freq ........... %llu\n\
  mode ........... %d [%s]\n",
				data.src == XML ? "XML" : data.src == UI ? "UI" :
					data.src == SRVR ? "SRVR" : "RIG",
				data.freq,
				data.imode,
				selrig->modes_.at(data.imode).c_str());
		prstr.assign(str);
		str[0] = 0;
		if (selrig->has_FILTER) {
			snprintf(str, sizeof(str), "\
  filter ......... %s\n\
  bwt index ...... %2d, [%s] [%s]\n",
				selrig->FILT(selrig->get_FILT(data.imode)),
					data.iBW,
					(data.iBW > 256 && selrig->has_dsp_controls) ?
						dsplo.at(data.iBW & 0x7F).c_str() : bwt.at(data.iBW).c_str(),
					(data.iBW > 256 && selrig->has_dsp_controls) ?
						dsphi.at((data.iBW >> 8) & 0x7F).c_str() : ""
				);
			} else {
				snprintf(str, sizeof(str), "\
  filter ......... %s\n\
  bwt index ...... %2d, [%s]\n",
					selrig->FILT(selrig->get_FILT(data.imode)),
					data.iBW,
					bwt.at(data.iBW).c_str() );
			}
		prstr.append(str);
		str[0] = 0;
		snprintf( str, sizeof(str), "\
  split .......... %4d, power_control . %4.1f, volume_control  %4d\n\
  attenuator ..... %4d, preamp ........ %4d, rf gain ....... %4d\n\
  if_shift ....... %4d, shift val ..... %4d\n\
  auto notch ..... %4d, notch ......... %4d, notch value ... %4d\n\
  noise .......... %4d, nr ............ %4d, nr val ........ %4d\n\
  mic gain ....... %4d, agc level ..... %4d, squelch ....... %4d\n\
  compression .... %4d, compON ........ %4d\n",
			data.split,
			data.power_control,
			data.volume_control,
			data.attenuator,
			data.preamp,
			data.rf_gain,
			data.if_shift,
			data.shift_val,
			data.auto_notch,
			data.notch,
			data.notch_val,
			data.noise,
			data.nr,
			data.nr_val,
			data.mic_gain,
			data.agc_level,
			data.squelch,
			data.compression,
			data.compON
		);
		prstr.append(str);
		return prstr;
	} catch (const std::exception& e) {
		LOG_ERROR("%s", e.what());
	}
	return "";
}

