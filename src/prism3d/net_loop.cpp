// Network interface inside the program (0x8990-0x8b64). All names: ours.
#include "prism3d/net.h"
#include "prism3d/new.h"

struct net_loop_addr_t : public net_addr_t {  // size 0x10
	unsigned short port;       // 0xc
};

class net_loop_t : public net_if_t {
public:
	virtual int open();
	virtual int close();
	virtual int set_addr(net_addr_t *a, const char *host, unsigned short port);
	virtual int connect(net_addr_t *a);
	virtual int bind(net_addr_t *a);
	virtual int send(net_addr_t *to, const void *buf, int size);
	virtual const char *addr_str(net_addr_t *a);
	virtual net_addr_t *addr_alloc();
	virtual void addr_free(net_addr_t *a);
	virtual bool is_loop();
};

static bmem_manager addr_mm;
static vdatalist_t addrs;
static const char *loop_name = "loop";

int net_loop_t::set_addr(net_addr_t *a, const char *host, unsigned short port)
{
	net_loop_addr_t *la = (net_loop_addr_t *)a;

	la->port = port;
	la->iface = this;
	return 0;
}

const char *net_loop_t::addr_str(net_addr_t *a)
{
	return loop_name;
}

int net_loop_t::open()
{
	opened = 1;
	return 0;
}

int net_loop_t::close()
{
	opened = 0;
	return 0;
}

int net_loop_t::connect(net_addr_t *a)
{
	connected = 1;
	return 0;
}

int net_loop_t::bind(net_addr_t *a)
{
	bound = 1;
	return 0;
}

int net_loop_t::send(net_addr_t *to, const void *buf, int size)
{
	return size;
}

net_addr_t *net_loop_t::addr_alloc()
{
	vdatalist_t::node_t *node = addrs.append();
	net_addr_t *a = (net_addr_t *)vdatalist_t::get_data(node);

	a->node = node;
	a->iface = this;
	a->refs = 1;
	num_addrs++;
	return a;
}

void net_loop_t::addr_free(net_addr_t *a)
{
	addrs.remove_pos(a->node);
	num_addrs--;
}

bool net_loop_t::is_loop()
{
	return true;
}

static net_if_t *net_loop_create()
{
	return new net_loop_t;
}

static void net_loop_destroy(net_if_t *n)
{
	delete n;
}

static net_driver_t loop_driver = { "loop", net_loop_create, net_loop_destroy };

void net_loop_init()
{
	vdatalist_t::init_mm_only(sizeof(net_loop_addr_t), 64, &addr_mm);
	addrs.init_mm(&addr_mm);
	net_register(&loop_driver, NET_LOOP);
}

void net_loop_shutdown()
{
	if (addrs.get_count())
		addrs.remove_all();
}
