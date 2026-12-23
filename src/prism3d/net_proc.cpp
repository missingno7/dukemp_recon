// Process of the network (0x8b70-0x967a): it owns the interfaces, the packets and the sockets. All names: ours.
#include <stdlib.h>
#include <string.h>
#include "prism3d/net.h"
#include "prism3d/new.h"
#include "prism3d/process.h"

#define NET_PACKET_SIZE 0x2800

static net_proc_t *net_proc;

net_proc_t::net_proc_t(void *handle) : dlguard_proc_t(handle)
{
	set_name("net");
	vdatalist_t::init_mm_only(sizeof(net_socket_t), 32, &socket_mm);
	vdatalist_t::init_mm_only(sizeof(net_buf_t), 512, &buf_mm);
	vptrlist_t::init_mm_only(512, &list_mm);
	types = 0;
	num_types = 0;
	ifs.init_mm(&list_mm);
	bufs.init_mm(&buf_mm);
	sockets.init_mm(&socket_mm);
}

net_proc_t::~net_proc_t()
{
	mem_sys_free(types);
}

void net_proc_t::system()
{
	dlguard_proc_t::system();
}

net_buf_t *net_proc_t::buf_alloc()
{
	vdatalist_t::node_t *node = bufs.append();
	net_buf_t *b = (net_buf_t *)vdatalist_t::get_data(node);

	b->node = node;
	b->unk_84 = -1;
	b->total = 0xffff;
	b->len = 0;
	b->next = 0;
	b->refs = 1;
	b->addr = 0;
	lock();
	return b;
}

void net_proc_t::buf_free(net_buf_t *b)
{
	while (b) {
		net_buf_t *next = b->next;
		bufs.remove_pos(b->node);
		unlock();
		b = next;
	}
}

net_socket_t *net_proc_t::socket_alloc()
{
	net_socket_t *s = new net_socket_t;

	s->node = sockets.append(s);
	s->in_reliable.init_mm(&list_mm);
	s->in_unreliable.init_mm(&list_mm);
	s->out_reliable.init_mm(&list_mm);
	s->out_unreliable.init_mm(&list_mm);
	lock();
	return s;
}

void net_proc_t::socket_free(net_socket_t *s)
{
	sockets.remove_pos(s->node);
	delete s;
	unlock();
}

unsigned short net_proc_t::port_alloc(net_socket_t *s, unsigned short port)
{
	if (port != NET_ANY)
		port = ports.get(port);
	else
		port = ports.get(-1);
	ports.set_data(port, s);
	return port;
}

void net_proc_t::port_reserve(unsigned short port, bool on)
{
	ports.reserve(port, on);
}

net_socket_t *net_proc_t::port_find(unsigned short port)
{
	return (net_socket_t *)ports.get_data(port);
}

void net_proc_t::port_release(unsigned short port)
{
	ports.release(port);
}

void net_proc_t::register_type(const net_driver_t *driver, int id)
{
	types = (net_type_t *)mem_sys_realloc(types, (num_types + 1) * sizeof(net_type_t));
	net_type_t *t = &types[num_types++];
	t->id = id;
	t->driver = driver;
	message("registering device (%s)", driver->name);
}

net_if_t *net_proc_t::if_create(int id)
{
	net_type_t *t = types;
	unsigned int i;

	for (i = 0; i < num_types; t++, i++) {
		if (t->id == id)
			break;
	}
	if (i == num_types)
		return 0;
	net_if_t *n = t->driver->create();
	n->type = t;
	lock();
	return n;
}

void net_proc_t::if_destroy(net_if_t *n)
{
	n->type->driver->destroy(n);
	unlock();
}

void net_proc_t::if_attach(net_if_t *n)
{
	ifs.insert(n);
	lock();
}

void net_proc_t::if_detach(net_if_t *n)
{
	ifs.remove_ptr(n);
	unlock();
}

void net_proc_t::poll()
{
	for (vptrlist_t::node_t *node = ifs.get_first(); node; node = node->next) {
		net_if_t *n = (net_if_t *)node->ptr;
		net_addr_t *from;
		char buf[NET_PACKET_SIZE];
		int size;

		while ((size = n->recv(&from, buf, sizeof(buf))) > 0) {
			mbio_t io;
			int to, port, total;
			bool reliable;
			net_vec_t v;

			io.open(buf, size);
			io.read(&to, 2);
			io.read(&port, 2);
			io.read(&total, 2);
			io.read(&reliable, 1);
			unsigned short to_port = to, from_port = port, size = total;
			v.base = io.tell();
			v.size = size;
			net_buf_t *b = net_buf_build(&v, 1);
			io.seek(size, 1);
			net_socket_t *s = net_port_find(to_port);
			if (!s->connected)
				b->addr = from;
			else
				from->release();
			b->port = from_port;
			s->queue_in(b, reliable);
		}
	}
}

void net_proc_t::flush()
{
	for (vptrlist_t::node_t *node = sockets.get_first(); node; node = node->next)
		net_socket_flush((net_socket_t *)node->ptr);
}

void net_init()
{
	net_proc = new net_proc_t(0);
	process_add(net_proc, (unsigned int)-1, 0, 0);
	net_loop_init();
	net_file_init();
}

void net_shutdown()
{
	net_loop_shutdown();
	net_file_shutdown();
}

net_buf_t *net_buf_alloc()
{
	return net_proc->buf_alloc();
}

void net_buf_free(net_buf_t *b)
{
	if (b->addr)
		b->addr->release();
	net_proc->buf_free(b);
}

unsigned short net_buf_release(net_buf_t *b)
{
	b->refs--;
	if (b->refs == 0) {
		net_buf_free(b);
		return 0;
	}
	return b->refs;
}

void net_register(const net_driver_t *driver, int id)
{
	net_proc->register_type(driver, id);
}

net_if_t *net_if_create(int id)
{
	return net_proc->if_create(id);
}

void net_if_destroy(net_if_t *n)
{
	net_proc->if_destroy(n);
}

const char *net_addr_type(net_addr_t *a)
{
	return a->iface->get_type(a);
}

const char *net_addr_str(net_addr_t *a)
{
	return a->iface->addr_str(a);
}

void net_queue_clear(vptrlist_t *l)
{
	for (vptrlist_t::node_t *node = l->get_first(); node; node = node->next) {
		net_buf_release((net_buf_t *)node->ptr);
		l->remove_pos(node);
	}
}

void net_socket_free(net_socket_t *s)
{
	s->close();
	net_queue_clear(&s->in_reliable);
	net_queue_clear(&s->in_unreliable);
	net_queue_clear(&s->out_reliable);
	net_queue_clear(&s->out_unreliable);
	net_proc->socket_free(s);
}

net_socket_t *net_socket_alloc()
{
	return net_proc->socket_alloc();
}

unsigned short net_port_alloc(net_socket_t *s, unsigned short port)
{
	return net_proc->port_alloc(s, port);
}

void net_port_reserve(unsigned short port, bool on)
{
	net_proc->port_reserve(port, on);
}

void net_port_release(unsigned short port)
{
	net_proc->port_release(port);
}

net_socket_t *net_port_find(unsigned short port)
{
	return net_proc->port_find(port);
}

void net_if_attach(net_if_t *n)
{
	net_proc->if_attach(n);
}

void net_if_detach(net_if_t *n)
{
	net_proc->if_detach(n);
}

net_buf_t *net_buf_build(const net_vec_t *v, unsigned int n)
{
	int total = 0;
	unsigned int i;

	for (i = 0; i < n; i++)
		total += v[i].size;
	net_buf_t *first = 0;
	net_buf_t *b = 0;
	for (i = n; i; i--) {
		unsigned int size = v->size;
		const char *p = (const char *)v->base;
		v++;

		while (size > 0) {
			if (!b || b->len == net_buf_t::SIZE) {
				net_buf_t *prev = b;
				b = net_buf_alloc();
				if (prev)
					prev->next = b;
				else {
					b->total = total;
					first = b;
				}
			}
			unsigned int part = net_buf_t::SIZE - b->len;
			if (size < part)
				part = size;
			memcpy(b->data + b->len, p, part);
			p += part;
			b->len += part;
			size -= part;
		}
	}
	return first;
}

void net_poll()
{
	net_proc->poll();
}

static void net_send_queue(net_socket_t *s, vptrlist_t *l, bool reliable)
{
	vptrlist_t::node_t *next;

	for (vptrlist_t::node_t *node = l->get_first(); node; node = next) {
		net_buf_t *b = (net_buf_t *)node->ptr;
		char buf[NET_PACKET_SIZE];
		mbio_t io;

		io.open(buf, sizeof(buf));
		unsigned short to = b->port;
		io.write(&to, 2);
		unsigned short port = s->id;
		io.write(&port, 2);
		unsigned short total = b->total;
		io.write(&total, 2);
		io.write(&reliable, 1);
		for (net_buf_t *part = b; part; part = part->next)
			io.write(part->data, part->len);
		b->addr->iface->send(b->addr, buf, (char *)io.tell() - buf);
		next = node->next;
		l->remove_pos(node);
		net_buf_release(b);
	}
}

void net_socket_flush(net_socket_t *s)
{
	net_send_queue(s, &s->out_reliable, true);
	net_send_queue(s, &s->out_unreliable, false);
}

void net_flush()
{
	net_proc->flush();
}
