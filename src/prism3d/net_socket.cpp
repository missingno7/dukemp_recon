// Network sockets (0x9680-0x9a12). All names: ours.
#include <string.h>
#include "prism3d/net.h"

net_socket_t::net_socket_t()
{
	connected = 0;
	opened = 0;
	unk_8 = 0;
	id = NET_ANY;
	remote_id = NET_ANY;
	addr = 0;
}

net_socket_t::~net_socket_t()
{
	if (addr) {
		addr->release();
		addr = 0;
	}
}

int net_socket_t::connect(unsigned short port)
{
	if (!opened)
		return -1;
	remote_id = port;
	connected = 1;
	return 0;
}

int net_socket_t::open(unsigned short port)
{
	int result = 0;

	id = net_port_alloc(this, port);
	if (id == NET_ANY)
		result = -1;
	else
		opened = 1;
	return result;
}

void net_socket_t::set_addr(net_addr_t *a)
{
	addr = a;
	a->addref();
}

int net_socket_t::pending(bool reliable)
{
	vptrlist_t *l = reliable ? &in_reliable : &in_unreliable;

	if (l->get_count())
		return ((net_buf_t *)l->get_first()->ptr)->total;
	return -1;
}

int net_socket_t::receive(void *buf, unsigned int size, unsigned short *port, net_addr_t **from, bool reliable)
{
	vptrlist_t *l = reliable ? &in_reliable : &in_unreliable;

	if (l->get_count()) {
		vptrlist_t::node_t *node = l->get_first();
		net_buf_t *b = (net_buf_t *)node->ptr;
		int total = 0;
		net_buf_t *first = b;

		if (b) {
			char *p = (char *)buf;
			do {
				unsigned int n = size;
				if (n >= b->len)
					n = b->len;
				total += n;
				memcpy(p, b->data, n);
				p += n;
				net_buf_t *next = b->next;
				if (port)
					*port = b->port;
				b = next;
			} while (b);
			if (from) {
				*from = first->addr;
				first->addr->addref();
			}
		}
		l->remove_pos(node);
		net_buf_release(first);
		return total;
	}
	return -1;
}

int net_socket_t::receive(void *buf, unsigned int size, bool reliable)
{
	return receive(buf, size, 0, 0, reliable);
}

int net_socket_t::send(const net_vec_t *v, unsigned int n, bool reliable, unsigned short port, net_addr_t *to)
{
	int size = -1;
	net_buf_t *b = net_buf_build(v, n);

	if (b) {
		size = b->total;
		b->addr = to;
		b->port = port;
		to->addref();
		queue_out(b, reliable);
	}
	return size;
}

int net_socket_t::send(const net_vec_t *v, unsigned int n, bool reliable)
{
	return send(v, n, reliable, remote_id, addr);
}

void net_socket_t::close()
{
	net_socket_flush(this);
	if (id != NET_ANY) {
		net_port_release(id);
		id = NET_ANY;
	}
	if (addr) {
		addr->release();
		addr = 0;
	}
	connected = 0;
	opened = 0;
}

void net_socket_t::queue_in(net_buf_t *b, bool reliable)
{
	if (reliable)
		in_reliable.append(b);
	else
		in_unreliable.append(b);
}

void net_socket_t::queue_out(net_buf_t *b, bool reliable)
{
	if (b->addr->iface->is_loop()) {
		net_socket_t *s = net_port_find(b->port);
		if (s) {
			b->port = id;
			s->queue_in(b, reliable);
		} else
			net_buf_release(b);
	} else {
		if (reliable)
			out_reliable.append(b);
		else
			out_unreliable.append(b);
	}
}
