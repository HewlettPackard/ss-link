/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2025 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_SERDES_CONDOR_H_
#define _SL_CORE_HW_SERDES_CONDOR_H_

#include "hw/sl_core_hw_serdes_addrs.h"

// FIXME: fill in addresses.  Need Condor firmware and/or AAPL.
static u16 serdes_addrs_condor[] = {
	[SERDES_DIG_COM_B_LANE_ADDR_0]                                         = 0xD110 /* 0xD190 */, /* Lane Addr 0 Reg     */
	[SERDES_MICRO_B_COM_RMI_MICRO_SDK_STATUS0]                             = 0xD90A /* 0xD21A */, /* Micro Status        */
	[SERDES_DIG_COM_REVID0]                                                = 0xD100,
	[SERDES_DIG_COM_REVID1]                                                = 0xD10A,
	[SERDES_DIG_COM_REVID2]                                                = 0xD10E,
	[SERDES_HW_VERSION]                                                    = 0xD0D8,
	[SERDES_MICRO_E_COM_MICRO_CORE_CLOCK_CONTROL0]                         = 0xDC00 /* 0xD240 */, /* Clock Control       */
	[SERDES_MICRO_E_COM_MICRO_CORE_RESET_CONTROL0]                         = 0xDC01 /* 0xD241 */, /* Reset Control       */
	[SERDES_MICRO_C_COM_RAM_CONTROL0]                                      = 0xDA07 /* 0xD227 */, /* RAM Control         */
	[SERDES_MICRO_A_COM_CLOCK_CONTROL0]                                    = 0xD800 /* 0xD200 */, /* Micro Clock Control */
	[SERDES_MICRO_A_COM_RESET_CONTROL0]                                    = 0xD801 /* 0xD201 */, /* Reset Control       */
	[SERDES_MICRO_A_COM_AHB_CONTROL0]                                      = 0xD802 /* 0xD202 */, /* RAM Init Control    */
	[SERDES_MICRO_A_COM_AHB_STATUS0]                                       = 0xD803 /* 0xD203 */, /* RAM init Status     */
	[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0]                            = 0xD907 /* 0xD217 */, /* CRC Control         */
	[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCSTATUS0]                             = 0xD908 /* 0xD218 */, /* CRC Status          */
	[SERDES_MICRO_A_COM_PRAMIF_CONTROL0]                                   = 0xD80C /* 0xD20C */, /* PRAM Control        */
	[SERDES_MICRO_A_COM_PRAMIF_AHB_WRADDR_LSW]                             = 0xD80D /* 0xD20D */, /* PRAM WR Addr Lower  */
	[SERDES_MICRO_A_COM_PRAMIF_AHB_WRADDR_MSW]                             = 0xD80E /* 0xD20E */, /* PRAM WR Addr Upper  */
	[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0]                                = 0xD23E,
	[SERDES_MICRO_C_COM_RAM_CONTROL2]                                      = 0xDA0E /* 0xD22E */, /* Micro RAM Stack     */
	[SERDES_COMMON_CLOCK]                                                  = 0xD19D,
	[SERDES_MDIO_MMDSEL_AER_COM_MDIO_BRCST_PORT_ADDR]                      = 0xFFDC,
	[SERDES_RXTXCOM_CKRST_CTRL_RXTXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL] = 0x5001 /* 0xD0B1 */, /* Lane Enable         */
	[SERDES_CORE_PLL_COM_TOP_USER_CONTROL]                                 = /* ?? */ 0xD184,     /* PLL Reset           */
	[SERDES_DIG_COM_RESET_CONTROL_PMD]                                     = 0xD101 /* 0xD101 */, /* Reset Control       */
	[SERDES_CORE_PLL_COM_RESET_CONTROL_PLL_DP]                             = 0xD182,
	[SERDES_PLL_RESET2]                                                    = /* ?? */ 0xD119,     /* PLL Reset2          */
	[SERDES_AMS_PLL_COM_PLL_CONTROL_10]                                    = 0xC00A /* 0xD11A */, /* PLL Div Control 0   */
	[SERDES_AMS_PLL_COM_PLL_CONTROL_11]                                    = 0xC00B /* 0xD11B */, /* PLL Div Control 1   */
	[SERDES_AMS_PLL_COM_PLL_CONTROL_12]                                    = 0xC00C /* 0xD11C */, /* PLL Div Control 2   */
	[SERDES_PLL_CAL_COM_STS_0]                                             = 0xC312 /* 0xD148 */, /* PLL Cal Status      */
	[SERDES_TXCOM_CKRST_CTRL_TXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL]     = 0x5401 /* 0xD1D1 */, /* TX Lane Enable      */
	[SERDES_TXCOM_CKRST_CTRL_TXCOM_LN_S_RSTB_CONTROL]                      = 0xD1DE,
	[SERDES_RXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL]                      = 0x5301 /* 0xD1C1 */, /* RX Lane Enable      */
	[SERDES_RXCOM_CKRST_CTRL_RXCOM_LN_S_RSTB_CONTROL]                      = 0xD1CE,
	[SERDES_PLL_COM_PLL_CONTROL_2]                                         = 0xD112,
	[SERDES_PLL_COM_PLL_CONTROL_1]                                         = 0xD111,
	[SERDES_PLL_COM_PLL_CONTROL_4]                                         = 0xD114,
	[SERDES_PLL_POWER_DOWN]                                                = 0xC204 /* 0xD327 */, /* PLL Power Down      */
	[SERDES_PLL_COM_B_PLL_CTRL_0]                                          = 0xD320,
	[SERDES_PLL_COM_B_PLL_CTRL_2]                                          = 0xD322,
	[SERDES_PLL_COM_B_PLL_CTRL_1]                                          = 0xD321,
	[SERDES_PLL_CONTROL]                                                   = /* ?? */ 0xD110,     /* PLL Control         */
	[SERDES_PLL_COM_PLL_CONTROL_3]                                         = 0xD113,
	[SERDES_PLL_COM_B_PLL_CTRL_3]                                          = 0xD323,
	[SERDES_PLL_SELECT]                                                    = 0xD11D,
	[SERDES_PLL_FW_API_DATA0]                                              = 0xC20D /* 0xD18D */, /* PLL FW API Data 0   */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL0]                                     = 0x7603 /* 0xD133 */, /* TX FIR Tap0         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL1]                                     = 0x7604 /* 0xD134 */, /* TX FIR Tap1         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL2]                                     = 0x7605 /* 0xD135 */, /* TX FIR Tap2         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL3]                                     = 0x7606 /* 0xD136 */, /* TX FIR Tap3         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL4]                                     = 0x7607 /* 0xD137 */, /* TX FIR Tap4         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL5]                                     = 0x7608 /* 0xD138 */, /* TX FIR Tap5         */
	[SERDES_CDR_CONTROL_0]                                                 = 0xD590,
	[SERDES_FW_API_DATA0]                                                  = 0x510D /* 0xD1AD */, /* RX FW API Data 0    */
	[SERDES_AMS_TX_TXCONTROL_3]                                            = 0xD0D3,
	[SERDES_TX_PI_TXPICONTROL_5]                                           = 0xD0A5,
	[SERDES_TX_PI_TXPICONTROL_0]                                           = 0xD0A0,
	[SERDES_RX_MISC_CONFIG]                                                = 0x6003 /* 0xD163 */, /* RX Misc Config      */
	[SERDES_TLB_TX_TLB_TX_PAM4_CONFIG_0]                                   = 0x6395 /* 0xD175 */, /* TX PAM4 Config      */
	[SERDES_RX_CKRST_CTRL_RX_CLOCK_N_RESET_DEBUG_CONTROL]                  = 0xD1A7,
	[SERDES_RX_CKRST_CTRL_RX_LANE_CLK_RESET_N_POWERDOWN_CONTROL]           = 0xD1A1,
	[SERDES_LINKTRN_IEEE_TX_LINKTRNIT_BASE_R_PMD_CONTROL]                  = 0x0096 /* 0x0096 */, /* Link Train Control  */
	[SERDES_LINKTRN_IEEE_TX_LINKTRNIT_BASE_R_PMD_STATUS]                   = 0x009C /* 0x0097 */, /* Link Train Status   */
	[SERDES_TLB_RX_DIG_LPBK_CONFIG]                                        = 0x6002 /* 0xD162 */, /* RX Digital Loopback */
	[SERDES_TX_CKRST_CTRL_TX_CLOCK_N_RESET_DEBUG_CONTROL]                  = 0xD1B7,
	[SERDES_TX_CKRST_CTRL_TX_LANE_CLK_RESET_N_POWERDOWN_CONTROL]           = 0xD1B1,
	[SERDES_TX_FED_TXFIR_MISC_CONTROL0]                                    = 0xD131,
	[SERDES_TLB_TX_TXMISC_CONFIG]                                          = 0x6303 /* 0xD173 */, /* TX Misc Config      */
	[SERDES_TLB_TX_RMT_LPBK_CONFIG]                                        = 0x6302 /* 0xD172 */, /* TX Remote Loopback  */
	[SERDES_TLB_TX_PRBS_GEN_CONFIG]                                        = 0x6301 /* 0xD171 */, /* TX PRBS Config 1    */
	[SERDES_TLB_TX_PATT_GEN_CONFIG]                                        = 0x6300 /* 0xD170 */, /* TX PRBS Config 0    */
	[SERDES_TLB_RX_PRBS_CHK_CONFIG]                                        = 0x6001 /* 0xD161 */, /* RX PRBS Config      */
	[SERDES_MICRO_A_COM_AHB_RDADDR_MSW]                                    = 0xD209,
	[SERDES_MICRO_A_COM_AHB_RDADDR_LSW]                                    = 0xD208,
	[SERDES_MICRO_A_COM_AHB_RDDATA_LSW]                                    = 0xD20A,
	[SERDES_DIG_COM_TOP_USER_CONTROL_0]                                    = 0xD104,
};

#endif /* _SL_CORE_HW_SERDES_CONDOR_H_ */
