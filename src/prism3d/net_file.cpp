// Network interface that writes the packets to a file or reads them from it (0x8460-0x88e4): demos. All names: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "prism3d/net.h"
#include "prism3d/prism3d.h"
#include "prism3d/new.h"
#include "prism3d/vfs.h"

struct net_file_addr_t : public net_addr_t {  // size 0x14
	void *file;                // 0xc
	unsigned short record;     // 0x10
};

class net_file_t : public net_if_t {  // size 0x48
public:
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

	int recording;       // 0x2c
	void *file;          // 0x30
	long start;          // 0x34
	int frames;          // 0x38
	float time;          // 0x3c
	bool have_time;      // 0x40
	float frame_time;    // 0x44
};

static vdatalist_t addrs;
static bmem_manager addr_mm;
static char addr_name[32];

int net_file_t::set_addr(net_addr_t *a, const char *host, unsigned short port)
{
	net_file_addr_t *fa = (net_file_addr_t *)a;

	fa->file = (void *)host;
	fa->record = port;
	fa->iface = this;
	return 0;
}

const char *net_file_t::addr_str(net_addr_t *a)
{
	v_snprintf0(addr_name, sizeof(addr_name), "file:#%p", ((net_file_addr_t *)a)->file);
	return addr_name;
}

int net_file_t::ioctl(int cmd, void *arg)
{
	switch (cmd) {
	case NET_RESET_TIME:
		time = 0.0f;
		return 0;
	case NET_ADD_TIME:
		time += *(float *)arg;
		return 0;
	}
	return -1;
}

int net_file_t::open()
{
	opened = 1;
	return 0;
}

int net_file_t::close()
{
	if (opened) {
		if (recording) {
			long pos = vfs_seek(file, 0, 1);
			vfs_seek(file, start, 0);
			int n = frames;
			vfs_write(file, &n, 4);
			vfs_seek(file, pos, 0);
		}
		opened = 0;
	}
	return 0;
}

int net_file_t::connect(net_addr_t *a)
{
	if (!opened)
		return -1;
	connected = 1;
	return 0;
}

int net_file_t::bind(net_addr_t *a)
{
	net_file_addr_t *fa = (net_file_addr_t *)a;
	int n;

	file = fa->file;
	if (!opened)
		return -1;
	time = 0.0f;
	if (fa->record) {
		frames = 0;
		start = vfs_seek(file, 0, 1);
		n = frames;
		vfs_write(file, &n, 4);
		bound = 1;
		recording = 1;
	} else {
		vfs_read(file, &n, 4);
		frames = n;
		recording = 0;
		have_time = false;
		bound = 1;
	}
	return 0;
}

int net_file_t::send(net_addr_t *to, const void *buf, int size)
{
	net_file_addr_t *fa = (net_file_addr_t *)to;

	if (!opened)
		return -1;
	if (recording) {
		vfs_write(fa->file, &time, 4);
		unsigned short n = size;
		vfs_write(fa->file, &n, 2);
		vfs_write(fa->file, buf, size);
		frames++;
	}
	return size;
}

int net_file_t::recv(net_addr_t **from, void *buf, int size)
{
	int n = -1;

	if (!opened || !bound)
		return -1;
	if (frames && !recording) {
		if (!have_time) {
			if (vfs_read(file, &frame_time, 4) == 4)
				have_time = true;
			else
				error("<file> can't read frame time (%s)", v_strerror(*v_errno_addr()));
		}
		if (frame_time <= time) {
			unsigned short len;

			vfs_read(file, &len, 2);
			n = len;
			if (n <= size) {
				vfs_read(file, buf, n);
				if (from) {
					net_file_addr_t *fa = (net_file_addr_t *)addr_alloc();
					*from = fa;
					fa->file = file;
					fa->record = 0;
				}
			} else {
				error("<file> buffer limit exceeded (%d -> %d)", n, size);
				if (vfs_seek(file, n, 1) < 0)
					error("<file> vfs seek/skip failed");
				n = -1;
			}
			frames--;
			have_time = false;
		}
	}
	return n;
}

net_addr_t *net_file_t::addr_alloc()
{
	vdatalist_t::node_t *node = addrs.append();
	net_addr_t *a = (net_addr_t *)vdatalist_t::get_data(node);

	a->node = node;
	a->iface = this;
	a->refs = 1;
	num_addrs++;
	return a;
}

void net_file_t::addr_free(net_addr_t *a)
{
	addrs.remove_pos(a->node);
	num_addrs--;
}

static net_if_t *net_file_create()
{
	return new net_file_t;
}

static void net_file_destroy(net_if_t *n)
{
	delete n;
}

static net_driver_t file_driver = { "file", net_file_create, net_file_destroy };

void net_file_init()
{
	vdatalist_t::init_mm_only(sizeof(net_file_addr_t), 64, &addr_mm);
	addrs.init_mm(&addr_mm);
	net_register(&file_driver, NET_FILE);
}

void net_file_shutdown()
{
	if (addrs.get_count())
		addrs.remove_all();
}
