// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <getopt.h>

#include "linktool.h"

static void lt_help()
{
	printf("linktool [options]\n");
	printf("  options:  --cmd <cmd>       = command\n");
	printf("                                  sbus_wr     = sbus write\n");
	printf("                                  sbus_rd     = sbus read\n");
	printf("                                  pmi_wr      = pmi write\n");
	printf("                                  pmi_rd      = pmi read\n");
	printf("                                  sbus_pmi_wr = pmi over sbus write\n");
	printf("                                  sbus_pmi_rd = pmi over sbus read\n");
	printf("                                  info        = serdes info\n");
	printf("                                  fw_load     = load the firmware into the serdes\n");
	printf("                                  core_init   = init the serdes core\n");
	printf("            --chip <chip>     = chip number\n");
	printf("            --ring <ring>     = ring number\n");
	printf("            --lane <lane>     = lane number\n");
	printf("            --pll <pll>       = pll number\n");
	printf("            --dev_id <id>     = device id\n");
	printf("            --dev_addr <addr> = device address\n");
	printf("            --reg_addr <reg>  = register\n");
	printf("            --pmi_addr <addr> = pmi address\n");
	printf("            --data <data>     = data\n");
	printf("            --debug           = enable debug logging\n");
	printf("            --log             = enable driver logging\n");
	printf("            --help | -h       = this help message\n");
}

static struct option long_options[] = {
	{"cmd",        required_argument, 0, 'x'},
	{"chip",       required_argument, 0, 'c'},
	{"ring",       required_argument, 0, 'r'},
	{"lane",       required_argument, 0, 'e'},
	{"pll",        required_argument, 0, 'p'},
	{"dev_id",     required_argument, 0, 'i'},
	{"dev_addr",   required_argument, 0, 'a'},
	{"reg_addr",   required_argument, 0, 'g'},
	{"pmi_addr",   required_argument, 0, 'm'},
	{"data",       required_argument, 0, 'd'},
	{"debug",      no_argument,       0, 'v'},
	{"log",        no_argument,       0, 'l'},
	{"help",       no_argument,       0, 'h'},
	{0,            0,                 0, 0}
};

#define CMD_SBUS_WR      11
#define CMD_SBUS_RD      12
#define CMD_PMI_WR       21
#define CMD_PMI_RD       22
#define CMD_SBUS_PMI_WR  31
#define CMD_SBUS_PMI_RD  32
#define CMD_INFO         41
#define CMD_FW_LOAD      51
#define CMD_CORE_INIT    52

static u8   dev_addr   = 0;
static u8   dev_id     = 0;
static bool log_enable = false;

int main(int argc, char *argv[])
{
	int       cmd;
	int       opt;
	int       idx;
	u8        chip;
	u8        ring;
	u8        lane;
	u8        pll;
	u8        reg_addr;
	u16       pmi_addr;
	u32       data32;

	while ((opt = getopt_long(argc, argv, "lh", long_options, &idx)) != -1) {
		switch (opt) {
		case 'x': // command
			if (strcmp(optarg, "sbus_wr") == 0) {
				cmd = CMD_SBUS_WR;
			} else if (strcmp(optarg, "sbus_rd") == 0) {
				cmd = CMD_SBUS_RD;
			} else if (strcmp(optarg, "pmi_wr") == 0) {
				cmd = CMD_PMI_WR;
			} else if (strcmp(optarg, "pmi_rd") == 0) {
				cmd = CMD_PMI_RD;
			} else if (strcmp(optarg, "sbus_pmi_wr") == 0) {
				cmd = CMD_SBUS_PMI_WR;
			} else if (strcmp(optarg, "sbus_pmi_rd") == 0) {
				cmd = CMD_SBUS_PMI_RD;
			} else if (strcmp(optarg, "info") == 0) {
				cmd = CMD_INFO;
			} else if (strcmp(optarg, "fw_load") == 0) {
				cmd = CMD_FW_LOAD;
			} else if (strcmp(optarg, "core_init") == 0) {
				cmd = CMD_CORE_INIT;
			} else {
				lt_help();
				return -1;
			}
			break;
		case 'c': // chip
			chip = strtoul(optarg, NULL, 0);
			break;
		case 'r': // ring
			ring = strtoul(optarg, NULL, 0);
			break;
		case 'e': // lane
			lane = strtoul(optarg, NULL, 0);
			break;
		case 'p': // pll
			pll = strtoul(optarg, NULL, 0);
			break;
		case 'i': // device id
			dev_id = strtoul(optarg, NULL, 0);
			break;
		case 'a': // device address
			dev_addr = strtoul(optarg, NULL, 0);
			break;
		case 'g': // register address
			reg_addr = strtoul(optarg, NULL, 0);
			break;
		case 'm': // pmi address
			pmi_addr = strtoul(optarg, NULL, 0);
			break;
		case 'd': // data
			data32 = strtoul(optarg, NULL, 0);
			break;
		case 'v': // debug
			cmds_log_set(1);
			aacs_log_set(1);
			break;
		case 'l': // log
			log_enable_set(true);
			break;
		case 'h':
		default:
			lt_help();
			return -1;
		}
	}

	aacs_connect();

	switch(cmd) {
	case CMD_INFO:
		lt_info_get();
		break;
	case CMD_FW_LOAD:
		lt_fw_load();
		break;
	case CMD_CORE_INIT:
		lt_core_init();
		break;
	case CMD_SBUS_WR:
		lt_sbus_wr(chip, ring, dev_addr, reg_addr, data32);
		break;
	case CMD_SBUS_RD:
		lt_sbus_rd(chip, ring, dev_addr, reg_addr, &data32);
		break;
	case CMD_PMI_WR:
		lt_pmi_wr(dev_id, lane, pll, pmi_addr, data32);
		break;
	case CMD_PMI_RD:
		lt_pmi_rd(dev_id, lane, pll, pmi_addr, &data32);
		break;
	case CMD_SBUS_PMI_WR:
		lt_sbus_pmi_wr(dev_addr, dev_id, lane, pll, pmi_addr, data32);
		break;
	case CMD_SBUS_PMI_RD:
		lt_sbus_pmi_rd(dev_addr, dev_id, lane, pll, pmi_addr, &data32);
		break;
	default:
		lt_help();
		break;
	}

	aacs_disconnect();

	return 0;
}

u8 lt_dev_addr_get()
{
	return dev_addr;
}

u8 lt_dev_id_get()
{
	return dev_id;
}

void log_enable_set(bool val)
{
	log_enable = val;
}

bool log_enable_get()
{
	return log_enable;
}

