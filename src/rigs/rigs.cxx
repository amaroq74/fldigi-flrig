// ----------------------------------------------------------------------------
// Copyright (C) 2014, 2020
//              David Freese, W1HKJ
//              Michael Black W9MDB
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

//=============================================================================
// Reference Transceiver unique drivers

#include "rigs.h"
#include "util.h"
#include "debug.h"
#include "rig_io.h"

#include "rig_lookup.h"

rigbase			rig_null;

RIG_AOR5K		rig_AOR5K;
RIG_FDMDUO		rig_FDMDUO;
RIG_FT100D		rig_FT100D;
RIG_FT450		rig_FT450;
RIG_FT450D		rig_FT450D;
RIG_FT710		rig_FT710;
RIG_FT736R		rig_FT736R;
RIG_FT747		rig_FT747;
RIG_FT747GX		rig_FT747GX;
RIG_FT757GX2	rig_FT757GX2;
RIG_FT767		rig_FT767;
RIG_FT817		rig_FT817;
RIG_FT817BB		rig_FT817BB;
RIG_FT818ND		rig_FT818ND;
RIG_FT847		rig_FT847;
RIG_FT857D		rig_FT857D;
RIG_FT890		rig_FT890;
RIG_FT897D		rig_FT897D;
RIG_FT891		rig_FT891;
RIG_FT900		rig_FT900;
RIG_FT920		rig_FT920;
RIG_FT950		rig_FT950;
RIG_FT990		rig_FT990;
RIG_FT990A		rig_FT990A;
RIG_FT991		rig_FT991;
RIG_FT991A		rig_FT991A;
RIG_FT1000		rig_FT1000;
RIG_FT1000MP	rig_FT1000MP;
RIG_FT1000MP_A	rig_FT1000MP_A;
RIG_FT2000		rig_FT2000;
RIG_FTdx10		rig_FTdx10;
RIG_FTdx101D	rig_FTdx101D;
RIG_FTdx101MP	rig_FTdx101MP;
RIG_FTdx1200	rig_FTdx1200;
RIG_FTdx3000	rig_FTdx3000;
RIG_FT5000		rig_FT5000;
RIG_FTdx9000	rig_FTdx9000;
RIG_FTX_1		rig_FTX_1;
RIG_IC703		rig_IC703;
RIG_IC705		rig_IC705;
RIG_IC706MKIIG	rig_IC706MKIIG;
RIG_IC718		rig_IC718;
RIG_IC728		rig_IC728;
RIG_IC735		rig_IC735;
RIG_IC746		rig_IC746;
RIG_IC746PRO	rig_IC746PRO;
RIG_IC751		rig_IC751;
RIG_IC756		rig_IC756;
RIG_IC756PRO	rig_IC756PRO;
RIG_IC756PRO2	rig_IC756PRO2;
RIG_IC756PRO3	rig_IC756PRO3;
RIG_IC7000		rig_IC7000;
RIG_IC7100		rig_IC7100;
RIG_IC7410		rig_IC7410;
RIG_IC7200		rig_IC7200;
RIG_IC7300		rig_IC7300;
RIG_IC7600		rig_IC7600;
RIG_IC7610		rig_IC7610;
RIG_IC7700		rig_IC7700;
RIG_IC7800		rig_IC7800;
RIG_IC7851		rig_IC7851;
RIG_IC9100		rig_IC9100;
RIG_IC9700		rig_IC9700;
RIG_IC910H		rig_IC910H;
RIG_ICF8101		rig_ICF8101;
RIG_ICR71		rig_ICR71;
RIG_K2			rig_K2;
RIG_K3			rig_K3;
RIG_KX3			rig_KX3;
RIG_KX2			rig_KX2;
RIG_K4			rig_K4;
RIG_PCR1000		rig_PCR1000;
RIG_RAY152		rig_RAY152;
RIG_TMD710		rig_TMD710;
RIG_TRXAVR		rig_TRXAVR;
RIG_TS140		rig_TS140;
RIG_TS440		rig_TS440;
RIG_TS450S		rig_TS450S;
RIG_TS480HX		rig_TS480HX;
RIG_TS480SAT	rig_TS480SAT;
RIG_TS570		rig_TS570;
RIG_TS590S		rig_TS590S;
RIG_TS590SG		rig_TS590SG;
RIG_TS790		rig_TS790;
RIG_TS850		rig_TS850;
RIG_TS890S		rig_TS890S;
RIG_TS950		rig_TS950;
RIG_TS870S		rig_TS870S;
RIG_TS940S		rig_TS940S;
RIG_TS990		rig_TS990;
RIG_TS2000		rig_TS2000;
RIG_TT516		rig_TT516;
RIG_TT535		rig_TT535;
RIG_TT538		rig_TT538;
RIG_TT550		rig_TT550;
RIG_TT563		rig_TT563;
RIG_TT566		rig_TT566;
RIG_TT588		rig_TT588;
RIG_TT599		rig_TT599;
RIG_XI5105		rig_XI5105;
RIG_Xiegu_G90	rig_XIG90;
RIG_G90v4		rig_G90v4;
RIG_X6100		rig_X6100;
RIG_X6200		rig_X6200;
RIG_PowerSDR	rig_PowerSDR;
RIG_FLEX1500	rig_FLEX1500;
RIG_TX500		rig_TX500;
RIG_QCXP		rig_QCXP;
RIG_QDX			rig_qdx;
RIG_QMX			rig_qmx;
RIG_SDR2_PRO	rig_sdr2;
RIG_TCI_SUNDX	rig_tci_sundx;
RIG_TCI_SUNPRO	rig_tci_sunpro;
RIG_TRUSDX		rig_trusdx;
RIG_SmartSDR    rig_smartsdr;
RIG_IC7760	rig_IC7760;

rig_entry rigs[] = {
	{ &rig_null, &rig_null.name_ },
	{ &rig_FDMDUO, &rig_FDMDUO.name_ },
	{ &rig_FT100D, &rig_FT100D.name_ },
	{ &rig_FT450, &rig_FT450.name_ },
	{ &rig_FT450D, &rig_FT450D.name_ },
	{ &rig_FT710, &rig_FT710.name_ },
	{ &rig_FT736R, &rig_FT736R.name_ },
	{ &rig_FT747, &rig_FT747.name_ },
	{ &rig_FT747GX, &rig_FT747GX.name_ },
	{ &rig_FT757GX2, &rig_FT757GX2.name_ },
	{ &rig_FT767, &rig_FT767.name_ },
	{ &rig_FT817, &rig_FT817.name_ },
	{ &rig_FT817BB, &rig_FT817BB.name_ },
	{ &rig_FT818ND, &rig_FT818ND.name_ },
	{ &rig_FT847, &rig_FT847.name_ },
	{ &rig_FT857D, &rig_FT857D.name_ },
	{ &rig_FT890, &rig_FT890.name_ },
	{ &rig_FT897D, &rig_FT897D.name_ },
	{ &rig_FT891, &rig_FT891.name_ },
	{ &rig_FT900, &rig_FT900.name_ },
	{ &rig_FT920, &rig_FT920.name_ },
	{ &rig_FT950, &rig_FT950.name_ },
	{ &rig_FT990, &rig_FT990.name_ },
	{ &rig_FT990A, &rig_FT990A.name_ },
	{ &rig_FT991, &rig_FT991.name_ },
	{ &rig_FT991A, &rig_FT991A.name_ },
	{ &rig_FT1000, &rig_FT1000.name_ },
	{ &rig_FT1000MP, &rig_FT1000MP.name_ },
	{ &rig_FT1000MP_A, &rig_FT1000MP_A.name_ },// 27
	{ &rig_FT2000, &rig_FT2000.name_ },
	{ &rig_FTdx10, &rig_FTdx10.name_ },
	{ &rig_FTdx101D, &rig_FTdx101D.name_ },
	{ &rig_FTdx101MP, &rig_FTdx101MP.name_ },
	{ &rig_FTdx1200, &rig_FTdx1200.name_ },
	{ &rig_FTdx3000, &rig_FTdx3000.name_ },
	{ &rig_FT5000, &rig_FT5000.name_ },
	{ &rig_FTdx9000, &rig_FTdx9000.name_ },
	{ &rig_FTX_1, &rig_FTX_1.name_ },
	{ &rig_IC703, &rig_IC703.name_ },
	{ &rig_IC705, &rig_IC705.name_ },
	{ &rig_IC706MKIIG, &rig_IC706MKIIG.name_ },// 39
	{ &rig_IC718, &rig_IC718.name_ },
	{ &rig_IC728, &rig_IC728.name_ },
	{ &rig_IC735, &rig_IC735.name_ },
	{ &rig_IC746, &rig_IC746.name_ },
	{ &rig_IC746PRO, &rig_IC746PRO.name_ },
	{ &rig_IC751, &rig_IC751.name_ },
	{ &rig_IC756, &rig_IC756.name_ },
	{ &rig_IC756PRO, &rig_IC756PRO.name_ },
	{ &rig_IC756PRO2, &rig_IC756PRO2.name_ },
	{ &rig_IC756PRO3, &rig_IC756PRO3.name_ },
	{ &rig_IC7000, &rig_IC7000.name_ },
	{ &rig_IC7100, &rig_IC7100.name_ },
	{ &rig_IC7200, &rig_IC7200.name_ },
	{ &rig_IC7300, &rig_IC7300.name_ },
	{ &rig_IC7410, &rig_IC7410.name_ },
	{ &rig_IC7600, &rig_IC7600.name_ },
	{ &rig_IC7610, &rig_IC7610.name_ },
	{ &rig_IC7700, &rig_IC7700.name_ },
	{ &rig_IC7800, &rig_IC7800.name_ },
	{ &rig_IC7851, &rig_IC7851.name_ },
	{ &rig_IC9100, &rig_IC9100.name_ },
	{ &rig_IC9700, &rig_IC9700.name_ },
	{ &rig_IC910H, &rig_IC910H.name_ },
	{ &rig_ICF8101, &rig_ICF8101.name_ },
	{ &rig_ICR71, &rig_ICR71.name_ },
	{ &rig_K2, &rig_K2.name_ },
	{ &rig_K3, &rig_K3.name_ },
	{ &rig_KX3, &rig_KX3.name_ },
	{ &rig_KX2, &rig_KX2.name_ },
	{ &rig_K4, &rig_K4.name_ },
	{ &rig_PCR1000, &rig_PCR1000.name_ },
	{ &rig_RAY152, &rig_RAY152.name_ },
	{ &rig_TMD710, &rig_TMD710.name_ },
	{ &rig_TRXAVR, &rig_TRXAVR.name_ },
	{ &rig_TS140, &rig_TS140.name_ },
	{ &rig_TS440, &rig_TS440.name_ },
	{ &rig_TS450S, &rig_TS450S.name_ },
	{ &rig_TS480HX, &rig_TS480HX.name_ },
	{ &rig_TS480SAT, &rig_TS480SAT.name_ },
	{ &rig_TS570, &rig_TS570.name_ },
	{ &rig_TS590S, &rig_TS590S.name_ },
	{ &rig_TS590SG, &rig_TS590SG.name_ },
	{ &rig_TS790, &rig_TS790.name_ },
	{ &rig_TS850, &rig_TS850.name_ },
	{ &rig_TS870S, &rig_TS870S.name_ },
	{ &rig_TS890S, &rig_TS890S.name_ },
	{ &rig_TS940S, &rig_TS940S.name_ },
	{ &rig_TS950, &rig_TS950.name_ },
	{ &rig_TS990, &rig_TS990.name_ },
	{ &rig_TS2000, &rig_TS2000.name_ },
	{ &rig_TT516, &rig_TT516.name_ },
	{ &rig_TT535, &rig_TT535.name_ },
	{ &rig_TT538, &rig_TT538.name_ },
	{ &rig_TT550, &rig_TT550.name_ },
	{ &rig_TT563, &rig_TT563.name_ },
	{ &rig_TT566, &rig_TT566.name_ },
	{ &rig_TT588, &rig_TT588.name_ },
	{ &rig_TT599, &rig_TT599.name_ },
	{ &rig_AOR5K, &rig_AOR5K.name_ },
	{ &rig_XI5105, &rig_XI5105.name_ },
	{ &rig_XIG90, &rig_XIG90.name_ },
	{ &rig_G90v4, &rig_G90v4.name_ },
	{ &rig_X6100, &rig_X6100.name_ },
	{ &rig_X6200, &rig_X6200.name_ },
	{ &rig_PowerSDR, &rig_PowerSDR.name_ },
	{ &rig_FLEX1500, &rig_FLEX1500.name_ },
	{ &rig_TX500, &rig_TX500.name_ },
	{ &rig_QCXP, &rig_QCXP.name_ },
	{ &rig_qdx, &rig_qdx.name_ },
	{ &rig_qmx, &rig_qmx.name_ },
	{ &rig_sdr2, &rig_sdr2.name_ },
	{ &rig_tci_sundx, &rig_tci_sundx.name_ },
	{ &rig_tci_sunpro, &rig_tci_sunpro.name_ },// 112
	{ &rig_trusdx, &rig_trusdx.name_ },
	{ &rig_smartsdr, &rig_smartsdr.name_ },
	{ &rig_IC7760, &rig_IC7760.name_ },
	{ nullptr, nullptr }

};

const std::string& rig_name_at(std::size_t index)
{
	return *rigs[index].name;
}

bool rig_is(const std::string& name, std::size_t index)
{
	return name == rig_name_at(index);
}

//=============================================================================


rigbase *rig_find(const std::string& name)
{
	for (std::size_t i = 0; rigs[i].rig != nullptr; ++i) {
		if (*rigs[i].name == name) {
			return rigs[i].rig;
		}
	}

	return nullptr;
}

const std::string *rig_name(const rigbase *rig)
{
	if (rig == nullptr) {
		return nullptr;
	}

	for (std::size_t i = 0; rigs[i].rig != nullptr; ++i) {
		if (rigs[i].rig == rig) {
			return rigs[i].name;
		}
	}

	return nullptr;
}

bool rig_is(const rigbase *rig, const std::string& name)
{
	const std::string *name_ptr = rig_name(rig);

	return name_ptr != nullptr && *name_ptr == name;
}
