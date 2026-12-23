// What port/tests needs in the program: a check without a window, and a script of events and console commands. The game does not use it.
// Option -portcheck: the program has started, mounted the archives and run its scripts, and has no window. It reads the files named in
// portcheck.in through the file system of the engine and writes size and CRC-32 of each to portcheck.out; port/tests/run.py compares them.
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include "prism3d/prism3d.h"
#include "prism3d/vfs.h"
#include "prism3d/cmd.h"
#include "prism3d/rend.h"
#include "port.h"

static unsigned int crc32(unsigned int crc, const unsigned char *p, int n)
{
	crc = ~crc;
	while (n--) {
		crc ^= *p++;
		for (int i = 0; i < 8; i++)
			crc = crc >> 1 ^ (crc & 1 ? 0xedb88320 : 0);
	}
	return ~crc;
}

void port_check()
{
	static unsigned char buf[65536];
	char name[512];
	FILE *in = fopen("portcheck.in", "rb"), *out = fopen("portcheck.out", "wb");

	while (in && out && fgets(name, sizeof(name), in)) {
		name[strcspn(name, "\r\n")] = 0;
		void *f = vfs_open(name, _O_RDONLY, 0);
		if (!f) {
			fprintf(out, "%s\tmissing\n", name);
			continue;
		}
		unsigned int crc = 0;
		int size = 0, n;
		while ((n = vfs_read(f, buf, sizeof(buf))) > 0) {
			crc = crc32(crc, buf, n);
			size += n;
		}
		vfs_close(f);
		fprintf(out, "%s\t%d\t%08x\n", name, size, crc);
	}
	if (in)
		fclose(in);
	if (out)
		fclose(out);
	message("<port> check done");
}

static char shot_name[256];

// The picture that is about to be shown, as PPM; the engine clears its buffer right after
static void shot()
{
	port_on_swap = 0;
	int w, h, bits;
	rend_get_params(&w, &h, &bits);
	rect_t r;
	r.l = r.b = 0.0f;
	r.r = (float)w;
	r.t = (float)h;
	unsigned char *buffer = (unsigned char *)malloc(w * h * 3);
	rend_get_image(buffer, &r);
	FILE *f = fopen(shot_name, "wb");
	if (f) {
		fprintf(f, "P6 %d %d 255\n", w, h);
		fwrite(buffer, 3, w * h, f);
		fclose(f);
	}
	free(buffer);
	message("<port> shot %s", shot_name);
}

// Environment variable DUKEMP_SCRIPT: a file with lines "MILLISECONDS WHAT", the time counted from the first call. WHAT is key NUMBER (down and
// up 50 ms later; numbers of port_event_t), keydown, keyup, pointer X Y, button NUMBER, pad X Y BUTTONS, shot FILE.ppm, or a command of the console.
// Called with the events of every frame; true: e is one more event.
bool port_script(port_event_t *e)
{
	static FILE *in;
	static bool started;
	static unsigned int start, next, up_time;
	static char line[512];
	static port_event_t up;
	unsigned int now = port_ms();

	if (!started) {
		started = true;
		const char *name = getenv("DUKEMP_SCRIPT");
		in = name ? fopen(name, "r") : 0;
		start = now;
	}
	if (up_time && now >= up_time) {
		*e = up;
		up_time = 0;
		return true;
	}
	while (in && !up_time) {
		if (!line[0]) {
			if (!fgets(line, sizeof(line), in)) {
				fclose(in);
				in = 0;
				return false;
			}
			line[strcspn(line, "\r\n")] = 0;
			next = strtoul(line, 0, 10);
		}
		if (now - start < next)
			return false;
		char what[512], *arg;
		strcpy(what, line + strspn(line, "0123456789 "));
		line[0] = 0;
		if (!what[0])
			continue;
		message("<port> %d: %s", now - start, what);
		arg = strchr(what, ' ');
		int word = arg ? (int)(arg++ - what) : 0;
		memset(e, 0, sizeof(*e));
		if (word == 4 && !strncmp(what, "shot", 4)) {
			v_strncpy0(shot_name, arg, sizeof(shot_name));
			port_on_swap = shot;
			continue;
		}
		if (word == 3 && !strncmp(what, "pad", 3)) {
			float x = 0.0f, y = 0.0f;
			int buttons = 0;
			sscanf(arg, "%f %f %d", &x, &y, &buttons);
			port_pad_test(x, y, buttons);
			continue;
		}
		if (word == 7 && !strncmp(what, "pointer", 7)) {
			e->type = PE_POINTER;
			sscanf(arg, "%d %d", &e->x, &e->y);
			return true;
		}
		bool button = word == 6 && !strncmp(what, "button", 6), down = word == 7 && !strncmp(what, "keydown", 7), key = word == 3 && !strncmp(what, "key", 3);
		if (button || down || key || (word == 5 && !strncmp(what, "keyup", 5))) {
			e->type = button ? PE_BUTTON_DOWN : down || key ? PE_KEY_DOWN : PE_KEY_UP;
			e->code = strtol(arg, 0, 0);
			if (button || key) {
				up = *e;
				up.type = button ? PE_BUTTON_UP : PE_KEY_UP;
				up_time = now + 50;
			}
			return true;
		}
		cmd_execute(what);
	}
	return false;
}
