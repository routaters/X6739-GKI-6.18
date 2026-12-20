/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __HELIO_DVFSRC_OPP_H
#define __HELIO_DVFSRC_OPP_H

#include <helio-dvfsrc-opp-mt6893.h>

struct opp_profile {
int vcore_uv;
int ddr_khz;
};

void set_opp_table(unsigned int vcore_dvfs_opp, int vcore_uv, int ddr_khz);
void set_vcore_opp(unsigned int vcore_dvfs_opp, int vcore_opp);
int get_vcore_opp(unsigned int opp);
int get_vcore_uv(unsigned int opp);
int get_cur_vcore_opp(void);
int get_cur_vcore_uv(void);
void set_ddr_opp(unsigned int vcore_dvfs_opp, int ddr_opp);
int get_ddr_opp(unsigned int opp);
int get_ddr_khz(unsigned int opp);
int get_cur_ddr_opp(void);
int get_cur_ddr_khz(void);
void set_vcore_uv_table(unsigned int vcore_opp, int vcore_uv);
int get_opp_ddr_freq(unsigned int ddr_opp);
void set_opp_ddr_freq(unsigned int ddr_opp, int ddr_freq);
int get_vcore_uv_table(unsigned int vcore_opp);
void set_pwrap_cmd(unsigned int vcore_opp, int pwrap_cmd);
int get_pwrap_cmd(unsigned int vcore_opp);
void dvfsrc_opp_level_mapping(void);

#endif
