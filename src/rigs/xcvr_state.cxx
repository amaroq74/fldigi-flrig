#include "xcvr_state.h"
#include "rigbase.h"
#include "debug.h"

#include <cstddef>
#include <cstdio>
#include <exception>
#include <sstream>
#include <vector>

namespace {

bool valid_index(const std::vector<std::string>& table, int index)
{
	return index >= 0 && static_cast<std::size_t>(index) < table.size();
}

// Diagnostic formatting must never assume that a rig has a table, or
// that a cached index remains valid after a mode change.
std::string table_label(const std::vector<std::string>& table, int index)
{
	if (table.empty()) return "N/A";
	if (!valid_index(table, index)) return "unknown";
	return table[index].empty() ? "N/A" : table[index];
}

void bandwidth_labels(rigbase& rig, const XCVR_STATE& data,
	std::string& low, std::string& high)
{
	low = "N/A";
	high.clear();

	// Do not pass an invalid mode to a mode-specific table accessor.
	if (!valid_index(rig.modes_, data.imode)) return;

	if (rig.has_dsp_controls && data.iBW > 256) {
		low = table_label(rig.lotable(data.imode), data.iBW & 0x7F);
		high = table_label(rig.hitable(data.imode),
			(data.iBW >> 8) & 0x7F);
	} else if (rig.has_bandwidth_control || rig.has_dsp_controls) {
		low = table_label(rig.bwtable(data.imode), data.iBW);
	}
}

} // namespace

std::string XCVR_STATE::summary(rigbase& rig) const
{
	try {
		std::stringstream str;
		std::string low, high;

		str << freq << ", " << table_label(rig.modes_, imode);
		bandwidth_labels(rig, *this, low, high);
		str << ", " << low;
		if (!high.empty()) str << ", " << high;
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
	std::string prstr;
	char str[1024];

	try {
		std::string mode = table_label(rig.modes_, data.imode);
		std::string low, high;
		bandwidth_labels(rig, data, low, high);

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
				mode.c_str());
		prstr.assign(str);
		str[0] = 0;

		const char *filter = "N/A";
		if (rig.has_FILTER && valid_index(rig.modes_, data.imode)) {
			const char *name = rig.FILT(rig.get_FILT(data.imode));
			if (name && *name) filter = name;
		}

		if (high.empty()) {
			snprintf(str, sizeof(str), "\
  filter ......... %s\n\
  bwt index ...... %2d, [%s]\n",
				filter, data.iBW, low.c_str());
		} else {
			snprintf(str, sizeof(str), "\
  filter ......... %s\n\
  bwt index ...... %2d, [%s] [%s]\n",
				filter, data.iBW, low.c_str(), high.c_str());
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

