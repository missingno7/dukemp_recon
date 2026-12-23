// Network interface UDP (0x9a20-0x9df5). Nothing registers it. All names: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <string.h>
#include <winsock.h>
#include "prism3d/net.h"
#include "prism3d/new.h"

struct net_udp_addr_t : public net_addr_t {  // size 0x1c
	struct sockaddr_in sa;     // 0xc
};

class net_udp_t : public net_if_t {  // size 0x30
public:
	virtual int open();
	virtual int close();
	virtual int set_addr(net_addr_t *a, const char *host, unsigned short port);
	virtual int connect(net_addr_t *a);
	virtual int bind(net_addr_t *a);
	virtual int send(net_addr_t *to, const void *buf, int size);
	virtual int recv(net_addr_t **from, void *buf, int size);
	virtual const char *addr_str(net_addr_t *a);
	virtual net_addr_t *addr_alloc();
	virtual void addr_free(net_addr_t *a);

	SOCKET sock;               // 0x2c
};

static vdatalist_t addrs;
static bmem_manager addr_mm;  // not used
static char addr_buffer[32];

int net_udp_t::set_addr(net_addr_t *a, const char *host, unsigned short port)
{
	net_udp_addr_t *ua = (net_udp_addr_t *)a;

	memset(&ua->sa, 0, sizeof(ua->sa));
	ua->sa.sin_family = AF_INET;
	ua->sa.sin_port = htons(port);
	if (!strcmp(host, "any"))
		ua->sa.sin_addr.s_addr = INADDR_ANY;
	else if (!strcmp(host, "bcast"))
		ua->sa.sin_addr.s_addr = INADDR_BROADCAST;
	else
		ua->sa.sin_addr.s_addr = inet_addr(host);
	ua->iface = this;
	return 0;
}

const char *net_udp_t::addr_str(net_addr_t *a)
{
	net_udp_addr_t *ua = (net_udp_addr_t *)a;

	v_snprintf0(addr_buffer, sizeof(addr_buffer), "%s:%d", inet_ntoa(ua->sa.sin_addr), ntohs(ua->sa.sin_port));
	return addr_buffer;
}

int net_udp_t::open()
{
	unsigned long on = 1;
	int size, len;

	sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (sock == INVALID_SOCKET) {
		error("<net> network error (%s)", WSAGetLastError());
		return -1;
	}
	ioctlsocket(sock, FIONBIO, &on);
	len = sizeof(size);
	getsockopt(sock, SOL_SOCKET, SO_SNDBUF, (char *)&size, &len);
	opened = 1;
	return 0;
}

int net_udp_t::close()
{
	if (opened)
		closesocket(sock);
	opened = 0;
	return 0;
}

int net_udp_t::connect(net_addr_t *a)
{
	if (!opened)
		return -1;
	connected = 1;
	return 0;
}

int net_udp_t::bind(net_addr_t *a)
{
	if (!opened)
		return -1;
	message("<udp> socket bound to (%s)", addr_str(a));
	if (::bind(sock, (struct sockaddr *)&((net_udp_addr_t *)a)->sa, sizeof(struct sockaddr_in)) == -1)
		return -1;
	bound = 1;
	return 0;
}

int net_udp_t::send(net_addr_t *to, const void *buf, int size)
{
	if (!opened)
		return -1;
	return sendto(sock, (const char *)buf, size, 0, (struct sockaddr *)&((net_udp_addr_t *)to)->sa, sizeof(struct sockaddr_in));
}

int net_udp_t::recv(net_addr_t **from, void *buf, int size)
{
	int len = sizeof(struct sockaddr_in);

	if (opened && bound) {
		unsigned long avail;

		if (ioctlsocket(sock, FIONREAD, &avail) == -1) {
			error("<net> network error (FIONREAD): %s", WSAGetLastError());
			return -1;
		}
		if (avail) {
			struct sockaddr_in sa;

			memset(&sa, 0, sizeof(sa));
			int n = recvfrom(sock, (char *)buf, size, 0, (struct sockaddr *)&sa, &len);
			if (n >= 0)
				return n;
			error("<net> i/o error");
		}
	}
	return -1;
}

net_addr_t *net_udp_t::addr_alloc()
{
	vdatalist_t::node_t *node = addrs.append();
	net_addr_t *a = (net_addr_t *)vdatalist_t::get_data(node);

	a->node = node;
	a->iface = this;
	a->refs = 1;
	num_addrs++;
	return a;
}

void net_udp_t::addr_free(net_addr_t *a)
{
	addrs.remove_pos(a->node);
	num_addrs--;
}

static net_if_t *net_udp_create()
{
	return new net_udp_t;
}

static void net_udp_destroy(net_if_t *n)
{
	delete n;
}

static net_driver_t udp_driver = { "udp", net_udp_create, net_udp_destroy };
