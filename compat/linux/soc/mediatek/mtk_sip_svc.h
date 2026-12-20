/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _COMPAT_LINUX_SOC_MEDIATEK_MTK_SIP_SVC_H
#define _COMPAT_LINUX_SOC_MEDIATEK_MTK_SIP_SVC_H

#include_next <linux/soc/mediatek/mtk_sip_svc.h>
#include <linux/arm-smccc.h>

#ifndef MTK_SIP_SMC_CALL
#define MTK_SIP_SMC_CALL(fn_id) \
ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL, ARM_SMCCC_SMC_64, \
   ARM_SMCCC_OWNER_SIP, (fn_id))
#endif

/* Verified from stock X6739 emi.ko (w0 = 0xC200050B, w1 = 4/5) */
#ifndef MTK_SIP_EMIMPU_CONTROL
#define MTK_SIP_EMIMPU_CONTROL MTK_SIP_SMC_CALL(0x050B)
#endif

#endif
