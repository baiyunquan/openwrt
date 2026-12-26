// SPDX-License-Identifier: GPL-2.0-only
/*
 * OPPO CKB01 SDX55 SysDaemon supervision over MHI IP_SW0.
 * Framing from Chibiaoiro/openwrt-ckb01 (24c3f69), GPL-2.0,
 * based on the OEM protocol and solact's hb6.sh.
 * https://gist.github.com/solact/c680794a7b2a0e52a846a26183e348a6
 */

#include <arpa/inet.h>
#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <syslog.h>
#include <unistd.h>

#define IFACE "mhi_swip0"
#define PORT 19888

/* 41 byte framing header of a request, followed by the JSON body */
static const char req[] =
	"\x80\x01\x00\x01\x00\x00\x00\x19"
	"message:MsgSendAndRecieve"
	"\x00\x00\x00\x00\x0b\x00\x01\x00\x00\x00\xa0"

	"{\n\t\"ApiName\" : \"HeartBeatSignal\",\n\t\"RequestBody\" : "
	"\"{\\n\\t\\\"ServProcName\\\" : \\\"service_daemon\\\",\\n\\t\\\"SessionId\\\" : 424242\\n}\\n\",\n"
	"\t\"ServiceName\" : \"SysDaemon\"\n}\n";

/* exactly 107 bytes, including the trailing NUL */
static const char reply[] =
	"\x80\x01\x00\x02\x00\x00\x00\x11"
	"MsgSendAndRecieve"
	"\x00\x00\x00\x00\x0b\x00\x00\x00\x00\x00\x46"
	"{\n\t\"ErrorCode\" : 0,\n\t\"ResponseBody\" : "
	"\"{\\n\\t\\\"ErrorCode\\\" : 0\\n}\\n\"\n}\n"
	"\x00";

#define REPLY_LEN	(sizeof(reply) - 1)

static struct sockaddr_in local, peer;

static bool exchange(int fd, bool client)
{
	struct timeval timeout = { .tv_sec = 3 };
	const char *msg = client ? req : reply;
	size_t len = client ? sizeof(req) : REPLY_LEN;
	char buf[512];
	ssize_t n;

	if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) ||
	    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)))
		return false;

	if (client) {
		/* Never fall through to the WAN while IP_SW0 is missing. */
		if (setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE, IFACE, sizeof(IFACE)) ||
		    connect(fd, (struct sockaddr *)&peer, sizeof(peer)))
			return false;
	} else {
		n = recv(fd, buf, sizeof(buf), 0);
		if (n <= 0)
			return false;
	}

	while (len) {
		n = send(fd, msg, len, MSG_NOSIGNAL);
		if (n <= 0)
			return false;
		msg += n;
		len -= n;
	}

	if (!client)
		return true;

	n = recv(fd, buf, REPLY_LEN, MSG_WAITALL);
	return n == REPLY_LEN && !memcmp(buf, reply, REPLY_LEN);
}

static int server(void)
{
	int fd, conn, one = 1;
	struct sockaddr_in from;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0)
		return 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
	if (bind(fd, (struct sockaddr *)&local, sizeof(local)) || listen(fd, 4)) {
		syslog(LOG_ERR, "Cannot listen: %m");
		close(fd);
		return 1;
	}

	for (;;) {
		socklen_t len = sizeof(from);

		conn = accept(fd, (struct sockaddr *)&from, &len);
		if (conn < 0) {
			if (errno == EINTR)
				continue;
			close(fd);
			return 1;
		}
		if (from.sin_addr.s_addr == peer.sin_addr.s_addr)
			exchange(conn, false);
		close(conn);
	}
}

int main(int argc, char **argv)
{
	bool ok, online = false;
	int fd;

	if (argc != 2)
		return 2;
	openlog("ckb01-hb", LOG_PID, LOG_DAEMON);
	local.sin_family = peer.sin_family = AF_INET;
	local.sin_port = peer.sin_port = htons(PORT);
	inet_pton(AF_INET, "169.254.10.1", &local.sin_addr);
	inet_pton(AF_INET, "169.254.10.2", &peer.sin_addr);

	if (!strcmp(argv[1], "listen"))
		return server();
	if (strcmp(argv[1], "send"))
		return 2;

	for (;;) {
		fd = socket(AF_INET, SOCK_STREAM, 0);
		ok = fd >= 0 && exchange(fd, true);
		if (fd >= 0)
			close(fd);
		if (online != ok) {
			online = ok;
			syslog(ok ? LOG_INFO : LOG_WARNING, "SDX55 heartbeat %s",
			       ok ? "confirmed" : "lost");
		}
		sleep(ok ? 9 : 2);
	}
}
