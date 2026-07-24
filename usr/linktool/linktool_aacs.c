// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include "linktool.h"

#define AACS_PORT 90
#define AACS_IP   "127.0.0.1"

static int fd  = -1;
static u8  log = 0;

void aacs_log_set(u8 val)
{
	log = val;
}

int aacs_connect()
{
	struct addrinfo      hints;
	struct addrinfo     *res;
	int                  opt;
	struct sockaddr_in6  serv_addr;
	int                  rtn;

	LOG_DBG(log, "aacs connect\n");

	memset(&hints, 0, sizeof(hints));
	memset(&serv_addr, 0, sizeof(serv_addr));

	fd = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
	LOG_DBG(log, "socket (fd = %d, errno = %d %s)\n", fd, errno, strerror(errno));

	hints.ai_family   = AF_INET6;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags    = AI_ADDRCONFIG | AI_V4MAPPED;

	rtn = getaddrinfo(AACS_IP, NULL, &hints, &res);
	LOG_DBG(log, "getaddrinfo (rtn = %d, errno = %d %s)\n", rtn, errno, strerror(errno));
	// FIXME: check this error
	memcpy(&serv_addr, res->ai_addr, res->ai_addrlen);
	freeaddrinfo(res);

	serv_addr.sin6_port = htons(AACS_PORT);
	opt = 1;
	setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt));

	rtn = connect(fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
	LOG_DBG(log, "connect (rtn = %d, errno = %d %s)\n", rtn, errno, strerror(errno));
	// FIXME: check this error

	return 0;
}

int aacs_send(char *cmd)
{
	ssize_t bytes;

	LOG_DBG(log, "aacs send\n");

	bytes = send(fd, cmd, strlen(cmd), MSG_NOSIGNAL);
	if (bytes < 0) {
		LOG_ERR("send failed");
		return -EIO;
	}

	LOG_DBG(log, "send (cmd = \"%s\", length = %lu, bytes = %ld)\n", cmd, strlen(cmd), bytes);
		
	if (bytes != (ssize_t)strlen(cmd)) {
		LOG_ERR("send (bytes = %ld)", bytes);
		return -EIO;
	}

	return 0;
}

int aacs_recv(u32 *data32)
{
	ssize_t bytes;
	char    result[1000]; // result is ASCII encoded binary

	LOG_DBG(log, "aacs recv\n");

	bytes = recv(fd, result, sizeof(result), 0);
	if (bytes < 0) {
		LOG_ERR("recv failed\n");
		return -EIO;
	}
	if (bytes == 0) {
		LOG_ERR("recv closed\n");
		return -ENOTCONN;
	}
	bytes--;
	result[bytes] = '\0';
	if (strstr(result, "ERROR")) {
		LOG_ERR("recv = %s\n", result);
		return -EIO;
	}

	*data32 = strtoul(result, NULL, 2);

	LOG_DBG(log, "recv (result = \"%s\", bytes = %ld, data = 0x%X)\n", result, bytes, *data32);

	return 0;
}

void aacs_disconnect()
{
	LOG_DBG(log, "aacs disconnect\n");

	close(fd);
}
