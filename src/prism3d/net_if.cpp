// Network interface, base class (0x88f0-0x8984): an interface that can do nothing. All names: ours.
#include "prism3d/net.h"

net_if_t::net_if_t()
{
	connected = 0;
	bound = 0;
	opened = 0;
	num_addrs = 0;
}

int net_if_t::open()
{
	return -1;
}

int net_if_t::close()
{
	return -1;
}

int net_if_t::ioctl(int cmd, void *arg)
{
	return -1;
}

int net_if_t::set_addr(net_addr_t *a, const char *host, unsigned short port)
{
	return -1;
}

int net_if_t::connect(net_addr_t *a)
{
	return -1;
}

int net_if_t::bind(net_addr_t *a)
{
	return -1;
}

int net_if_t::send(net_addr_t *to, const void *buf, int size)
{
	return -1;
}

int net_if_t::recv(net_addr_t **from, void *buf, int size)
{
	return -1;
}

bool net_if_t::is_loop()
{
	return false;
}

net_addr_t *net_if_t::addr_alloc()
{
	return 0;
}

void net_if_t::addr_free(net_addr_t *a)
{
}

const char *net_if_t::addr_str(net_addr_t *a)
{
	return 0;
}

const char *net_if_t::get_type(net_addr_t *a)
{
	return 0;
}
