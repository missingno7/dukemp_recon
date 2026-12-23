#ifndef PRISM3D_NET_H
#define PRISM3D_NET_H
// Network: interfaces ("loop", "udp", "file"), packets, sockets, and the process "net" that owns them. All names are ours, except the
// strings of the interfaces.
#include "prism3d/prism3d.h"
#include "p3/p3_containers.h"
#include "p3/p3_process.h"
#include "p3/p3_system.h"

class net_if_t;

enum {
	NET_LOOP,
	NET_UDP,
	NET_FILE = 3,
	NET_NUM_IF
};

enum {
	NET_ANY = 0xffff,         // any free number of a socket
	NET_FILE_PORT = 0xffd     // the socket of the demo file
};

// Address of the other side. Each interface derives its own form.
struct net_addr_t {  // size 0xc
	net_if_t *iface;
	vdatalist_t::node_t *node;  // 0x4
	int refs;                   // 0x8

	void addref() { refs++; }
	inline void release();
};

struct net_driver_t {
	const char *name;
	net_if_t *(*create)();
	void (*destroy)(net_if_t *n);
};

struct net_type_t {
	int id;
	const net_driver_t *driver;
};

enum net_ioctl_t {
	NET_ADD_TIME = 1,         // argument: float *
	NET_RESET_TIME
};

class net_if_t {  // size 0x2c
public:
	net_if_t();
	virtual int open();
	virtual int close();
	virtual int ioctl(int cmd, void *arg);
	virtual int set_addr(net_addr_t *a, const char *host, unsigned short port);
	virtual int connect(net_addr_t *a);
	virtual int bind(net_addr_t *a);
	virtual int send(net_addr_t *to, const void *buf, int size);
	virtual int recv(net_addr_t **from, void *buf, int size);
	virtual const char *addr_str(net_addr_t *a);
	virtual net_addr_t *addr_alloc();
	virtual void addr_free(net_addr_t *a);
	virtual bool is_loop();
	const char *get_type(net_addr_t *a);

	unsigned int connected : 1;  // 0x4
	unsigned int bound : 1;
	unsigned int opened : 1;
	char unk_8[0x18];
	int num_addrs;               // 0x20
	int unk_24;
	net_type_t *type;            // 0x28
};

inline void net_addr_t::release()
{
	if (--refs == 0)
		iface->addr_free(this);
}

struct net_vec_t {
	const void *base;
	unsigned int size;
};

// Part of a packet. The first one carries the values of the whole.
struct net_buf_t {  // size 0x98
	enum { SIZE = 128 };
	char data[SIZE];
	unsigned short total;       // 0x80
	unsigned short len;         // 0x82
	int unk_84;
	net_buf_t *next;            // 0x88
	vdatalist_t::node_t *node;  // 0x8c
	net_addr_t *addr;           // 0x90
	unsigned short port;        // 0x94, socket of the other side
	unsigned short refs;        // 0x96
};

class net_socket_t {  // size 0x6c
public:
	net_socket_t();
	~net_socket_t();
	int connect(unsigned short port);
	int open(unsigned short port);
	void set_addr(net_addr_t *a);
	int pending(bool reliable);
	int receive(void *buf, unsigned int size, unsigned short *port, net_addr_t **from, bool reliable);
	int receive(void *buf, unsigned int size, bool reliable);
	int send(const net_vec_t *v, unsigned int n, bool reliable, unsigned short port, net_addr_t *to);
	int send(const net_vec_t *v, unsigned int n, bool reliable);
	void close();
	void queue_in(net_buf_t *b, bool reliable);
	void queue_out(net_buf_t *b, bool reliable);

	unsigned short id;
	unsigned short remote_id;   // 0x2
	net_addr_t *addr;           // 0x4
	int unk_8;
	vptrlist_t::node_t *node;   // 0xc
	unsigned int connected : 1;  // 0x10
	unsigned int opened : 1;
	void *handle;               // 0x14, demo file
	vptrlist_t out_reliable;    // 0x18
	vptrlist_t out_unreliable;  // 0x2c
	vptrlist_t in_reliable;     // 0x40
	vptrlist_t in_unreliable;   // 0x54
	int unk_68;
};

class net_proc_t : public dlguard_proc_t {  // size 0x160
public:
	net_proc_t(void *handle);
	virtual ~net_proc_t();
	virtual void system();
	net_buf_t *buf_alloc();
	void buf_free(net_buf_t *b);
	net_socket_t *socket_alloc();
	void socket_free(net_socket_t *s);
	unsigned short port_alloc(net_socket_t *s, unsigned short port);
	void port_reserve(unsigned short port, bool on);
	net_socket_t *port_find(unsigned short port);
	void port_release(unsigned short port);
	void register_type(const net_driver_t *driver, int id);
	net_if_t *if_create(int id);
	void if_destroy(net_if_t *n);
	void if_attach(net_if_t *n);
	void if_detach(net_if_t *n);
	void poll();
	void flush();

	bmem_manager buf_mm;        // 0xd0
	bmem_manager socket_mm;     // 0xe4
	bmem_manager list_mm;       // 0xf8
	vdatalist_t bufs;           // 0x10c
	vptrlist_t sockets;         // 0x11c
	vptrlist_t ifs;             // 0x130
	net_type_t *types;          // 0x144
	unsigned int num_types;     // 0x148
	id_sys_t ports;             // 0x14c
};

void net_init();
void net_shutdown();
net_buf_t *net_buf_alloc();
void net_buf_free(net_buf_t *b);
unsigned short net_buf_release(net_buf_t *b);
void net_register(const net_driver_t *driver, int id);
net_if_t *net_if_create(int id);
void net_if_destroy(net_if_t *n);
const char *net_addr_type(net_addr_t *a);
const char *net_addr_str(net_addr_t *a);
void net_queue_clear(vptrlist_t *l);
void net_socket_free(net_socket_t *s);
net_socket_t *net_socket_alloc();
unsigned short net_port_alloc(net_socket_t *s, unsigned short port);
void net_port_reserve(unsigned short port, bool on);
void net_port_release(unsigned short port);
net_socket_t *net_port_find(unsigned short port);
void net_if_attach(net_if_t *n);
void net_if_detach(net_if_t *n);
net_buf_t *net_buf_build(const net_vec_t *v, unsigned int n);
void net_poll();
void net_socket_flush(net_socket_t *s);
void net_flush();

void net_file_init();
void net_file_shutdown();
void net_loop_init();
void net_loop_shutdown();

#endif
