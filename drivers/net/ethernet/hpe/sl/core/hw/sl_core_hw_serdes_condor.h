/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2025-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_SERDES_CONDOR_H_
#define _SL_CORE_HW_SERDES_CONDOR_H_

#include "hw/sl_core_hw_serdes_addrs.h"

static u16 serdes_addrs_condor[] = {
	[SERDES_DIG_COM_B_LANE_ADDR_0]                                         = 0xD110, /* Lane Addr 0 Reg     */
	[SERDES_MICRO_B_COM_RMI_MICRO_SDK_STATUS0]                             = 0xD90A, /* Micro Status        */
	[SERDES_DIG_COM_REVID0]                                                = 0xD100, /* revision id 0       */
	[SERDES_DIG_COM_REVID1]                                                = 0xD10A, /* revision id 1       */
	[SERDES_DIG_COM_REVID2]                                                = 0xD10E, /* revision id 2       */
	[SERDES_HW_VERSION]                                                    = 0x3404, /* TX Status           */
	[SERDES_MICRO_E_COM_MICRO_CORE_CLOCK_CONTROL0]                         = 0xDC00, /* Clock Control       */
	[SERDES_MICRO_E_COM_MICRO_CORE_RESET_CONTROL0]                         = 0xDC01, /* Reset Control       */
	[SERDES_MICRO_E_COM_MICRO_CORE_LOW_POWER_CONTROL0]                     = 0xDC05, /* Low Power Control   */
	[SERDES_MICRO_C_COM_RAM_CONTROL0]                                      = 0xDA07, /* RAM Control         */
	[SERDES_MICRO_A_COM_CLOCK_CONTROL0]                                    = 0xD800, /* Micro Clock Control */
	[SERDES_MICRO_A_COM_RESET_CONTROL0]                                    = 0xD801, /* Reset Control       */
	[SERDES_MICRO_A_COM_AHB_CONTROL0]                                      = 0xD802, /* RAM Init Control    */
	[SERDES_MICRO_A_COM_AHB_STATUS0]                                       = 0xD803, /* RAM init Status     */
	[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0]                            = 0xD907, /* CRC Control         */
	[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCSTATUS0]                             = 0xD908, /* CRC Status          */
	[SERDES_MICRO_A_COM_PRAMIF_CONTROL0]                                   = 0xD80C, /* PRAM Control        */
	[SERDES_MICRO_A_COM_PRAMIF_AHB_WRADDR_LSW]                             = 0xD80D, /* PRAM WR Addr Lower  */
	[SERDES_MICRO_A_COM_PRAMIF_AHB_WRADDR_MSW]                             = 0xD80E, /* PRAM WR Addr Upper  */
	[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0]                                = 0xDB0E, /* Micro rstb          */
	[SERDES_MICRO_C_COM_RAM_CONTROL2]                                      = 0xDA0E, /* Micro RAM Stack     */
	[SERDES_COMMON_CLOCK]                                                  = 0xD11D, /* Micro Common Clock  */
	[SERDES_MDIO_MMDSEL_AER_COM_MDIO_BRCST_PORT_ADDR]                      = 0xFFDC, /* MDIO Common Clock   */
	[SERDES_RXTXCOM_CKRST_CTRL_RXTXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL] = 0x5001, /* Lane Reset          */
	[SERDES_CORE_PLL_COM_TOP_USER_CONTROL]                                 = 0xC204, /* PLL Reset           */
	[SERDES_DIG_COM_RESET_CONTROL_PMD]                                     = 0xD101, /* Reset Control       */
	[SERDES_CORE_PLL_COM_RESET_CONTROL_PLL_DP]                             = 0xC202, /* Reset Control PLL   */
	[SERDES_PLL_RESET2]                                                    = 0xC00A, /* PLL Reset2          */
	[SERDES_PLL_ENABLE]                                                    = 0xC009, /* PLL Enable          */
	[SERDES_AMS_PLL_COM_PLL_CONTROL_10]                                    = 0xC00A, /* PLL Div Control 0   */
	[SERDES_AMS_PLL_COM_PLL_CONTROL_11]                                    = 0xC00B, /* PLL Div Control 1   */
	[SERDES_AMS_PLL_COM_PLL_CONTROL_12]                                    = 0xC00C, /* PLL Div Control 2   */
	[SERDES_PLL_CAL_COM_STS_0]                                             = 0xC312, /* PLL Cal Status      */
	[SERDES_TXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL]                      = 0x5401, /* TX Lane Enable      */
	[SERDES_TXCOM_CKRST_CTRL_TXCOM_LN_S_RSTB_CONTROL]                      = 0x540E, /* TX Lane rstb        */
	[SERDES_RXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL]                      = 0x5301, /* RX Lane Enable      */
	[SERDES_RXCOM_CKRST_CTRL_RXCOM_LN_S_RSTB_CONTROL]                      = 0x530E, /* RX Lane rstb        */
	[SERDES_PLL_COM_PLL_CONTROL_2]                                         = 0xC002, /* PLL Control 2       */
	[SERDES_PLL_COM_PLL_CONTROL_1]                                         = 0xC001, /* PLL Control 1       */
	[SERDES_PLL_COM_PLL_CONTROL_4]                                         = 0xC004, /* PLL Control 4       */
	[SERDES_PLL_POWER_DOWN]                                                = 0xC204, /* PLL Power Down      */
	[SERDES_PLL_POWER_DOWN_SELECT]                                         = 0xC307, /* PLL Power Dwn Selct */
	[SERDES_PLL_COM_B_PLL_CTRL_0]                                          = 0xC00E, /* PLL Control 15      */
	[SERDES_PLL_COM_B_PLL_CTRL_4]                                          = 0xC00F, /* PLL Control         */
	[SERDES_PLL_COM_B_PLL_CTRL_2]                                          = 0xC010, /* PLL Control 16      */
	[SERDES_PLL_COM_B_PLL_CTRL_1]                                          = 0xC00E, /* PLL Control 14      */
	[SERDES_PLL_CONTROL]                                                   = 0xC000, /* PLL Control 0       */
	[SERDES_PLL_COM_PLL_CONTROL_3]                                         = 0xC002, /* PLL Control 2       */
	[SERDES_PLL_COM_B_PLL_CTRL_3]                                          = 0xC003, /* PLL Control 3       */
	[SERDES_PLL_SELECT]                                                    = 0xC00D, /* PLL Control 13      */
	[SERDES_PLL_CORE_CONFIG]                                               = 0xC20D, /* PLL Core Config     */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL0]                                     = 0x7603, /* TX FIR Tap0         */
	[SERDES_TX_FED_TXFIR_TAP_ENABLE]                                       = 0x7610, /* TX FIR Tap enable   */
	[SERDES_TX_FED_TXFIR_TAP_LOAD]                                         = 0x7611, /* TX FIR Tap load     */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL1]                                     = 0x7605, /* TX FIR Tap1         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL2]                                     = 0x7606, /* TX FIR Tap2         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL3]                                     = 0x7603, /* TX FIR Tap3         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL4]                                     = 0x7607, /* TX FIR Tap4         */
	[SERDES_TX_FED_TXFIR_TAP_CONTROL5]                                     = 0x7608, /* TX FIR Tap5         */
	[SERDES_CDR_CONTROL_0]                                                 = 0x41C0, /* DFE Control         */
	[SERDES_RX_FW_API_DATA0]                                               = 0x510D, /* RX FW API Data 0    */
	[SERDES_AMS_TX_TXCONTROL_3]                                            = SERDES_ADDR_UNUSED,
	[SERDES_TX_PI_TXPICONTROL_5]                                           = SERDES_ADDR_UNUSED,
	[SERDES_TX_PI_TXPICONTROL_0]                                           = SERDES_ADDR_UNUSED,
	[SERDES_RX_MISC_CONFIG]                                                = 0x6003, /* RX Misc Config      */
	[SERDES_TLB_TX_TLB_TX_PAM4_CONFIG_0]                                   = 0x6305, /* TX PAM4 Config 0    */
	[SERDES_RX_CKRST_CTRL_RX_CLOCK_N_RESET_DEBUG_CONTROL]                  = 0x5107, /* TX Reset Debug CTRL */
	[SERDES_RX_CKRST_CTRL_RX_LANE_CLK_RESET_N_POWERDOWN_CONTROL]           = 0x5101, /* TX Power Down CTRL  */
	[SERDES_LINKTRN_IEEE_TX_LINKTRNIT_BASE_R_PMD_CONTROL]                  = 0x0096, /* Link Train Control  */
	[SERDES_LINKTRN_IEEE_TX_LINKTRNIT_BASE_R_PMD_STATUS]                   = 0x0097, /* Link Train Status   */
	[SERDES_TLB_RX_DIG_LPBK_CONFIG]                                        = 0x6002, /* RX Digital Loopback */
	[SERDES_TX_CKRST_CTRL_TX_CLOCK_N_RESET_DEBUG_CONTROL]                  = 0x5207, /* RX Reset Debug CTRL */
	[SERDES_TX_CKRST_CTRL_TX_LANE_CLK_RESET_N_POWERDOWN_CONTROL]           = 0x5201, /* TX Power Down CTRL  */
	[SERDES_TX_FED_TXFIR_MISC_CONTROL0]                                    = 0x7601, /* TFIR Micro Control  */
	[SERDES_TLB_TX_TXMISC_CONFIG]                                          = 0x7640, /* TX DP Invert CTRL   */
	[SERDES_TLB_TX_RMT_LPBK_CONFIG]                                        = 0x6302, /* TX Remote Loopback  */
	[SERDES_TLB_TX_PRBS_GEN_CONFIG]                                        = 0x6301, /* TX PRBS Config 1    */
	[SERDES_TLB_TX_PATT_GEN_CONFIG]                                        = 0x6300, /* TX PRBS Config 0    */
	[SERDES_TLB_RX_PRBS_CHK_CONFIG]                                        = 0x6001, /* RX PRBS Config      */
	[SERDES_MICRO_A_COM_AHB_RDADDR_MSW]                                    = 0xD809, /* RD Addr MSW         */
	[SERDES_MICRO_A_COM_AHB_RDADDR_LSW]                                    = 0xD808, /* RD Addr LSW         */
	[SERDES_MICRO_A_COM_AHB_RDDATA_LSW]                                    = 0xD80A, /* RD Data LSW         */
	[SERDES_DIG_COM_TOP_USER_CONTROL_0]                                    = 0xD104, /* User CTRL 0         */
	[SERDES_PLL_CONTROL_5]                                                 = 0xC005, /* PLL Control         */
	[SERDES_PLL_CONTROL_6]                                                 = 0xC006, /* PLL Control         */
	[SERDES_PLL_CONTROL_7]                                                 = 0xC007, /* PLL Control         */
	[SERDES_PLL_CONTROL_8]                                                 = 0xC008, /* PLL Control         */
	[SERDES_PLL_CONTROL_11]                                                = 0xC011, /* PLL Control         */
	[SERDES_PLL_CONTROL_12]                                                = 0xC012, /* PLL Control         */
	[SERDES_PLL_CONTROL_13]                                                = 0xC013, /* PLL Control         */
	[SERDES_PLL_CONTROL_15]                                                = 0xC015, /* PLL Control         */
	[SERDES_PLL_CONTROL_16]                                                = 0xC016, /* PLL Control         */
	[SERDES_PLL_CONTROL_18]                                                = 0xC018, /* PLL Control         */
	[SERDES_PLL_CONTROL_19]                                                = 0xC019, /* PLL Control         */
};

#endif /* _SL_CORE_HW_SERDES_CONDOR_H_ */
