/* granny.dll 0x46400-0x46c30: the file reader of the Bink decoder (struct bink_io) and its clock. All names are ours. */
#include <windows.h>
#include <string.h>
#include <mmsystem.h>
#include "granny/bink/bink_internal.h"
#include "granny/bink/bink_assembly.h"

static int timer_first = 1;                                      /* 0x6fdd8 */
static LARGE_INTEGER timer_frequency;                            /* 0x774c0, zero: timeGetTime is used */
static LARGE_INTEGER timer_start;                                /* 0x774b8 */

unsigned int milliseconds(void)
{
	LARGE_INTEGER now;

	if (timer_first) {
		timer_first = 0;
		if (QueryPerformanceFrequency(&timer_frequency)) {
			QueryPerformanceCounter(&timer_start);
		} else {
			timer_frequency.QuadPart = 0;
		}
	}
	if (timer_frequency.QuadPart) {
		QueryPerformanceCounter(&now);
		return (unsigned int)((now.QuadPart - timer_start.QuadPart) * 1000 / (unsigned __int64)timer_frequency.QuadPart);
	}
	return timeGetTime();
}

static __inline void wait_for_read_ahead(struct bink_io *io)
{
	while (io->ahead_lock) {
		Sleep(1);
		bink_feed_sound(io->owner);
	}
}

static void __stdcall file_close(struct bink_io *io);
static unsigned int __stdcall round_buffer_size(struct bink_io *io, unsigned int size);
static void __stdcall set_buffer(struct bink_io *io, void *buffer, unsigned int size, unsigned int file_size, int bytes_per_second);
static int __stdcall read_ahead(struct bink_io *io);
static int __stdcall read_header(struct bink_io *io, int offset, void *to, unsigned int size);
static unsigned int __stdcall read_frame(struct bink_io *io, unsigned int frame, int offset, void *to, unsigned int size);

int __stdcall file_open(struct bink_io *io, void const *source, unsigned int flags)
{
	memset(io, 0, sizeof(*io));
	if (flags & 0x800000) {
		io->handle = (void *)source;
		io->borrowed_handle = 1;
		io->base_offset = SetFilePointer((HANDLE)source, 0, 0, FILE_CURRENT);
	} else {
		io->handle = CreateFileA((char const *)source, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
			FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL, 0);
		if (io->handle == INVALID_HANDLE_VALUE) {
			io->handle = CreateFileA((char const *)source, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING,
				FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL, 0);
		}
		if (io->handle == INVALID_HANDLE_VALUE) {
			return 0;
		}
	}
	io->read_header = read_header;
	io->read_frame = read_frame;
	io->round_buffer_size = round_buffer_size;
	io->set_buffer = set_buffer;
	io->read_ahead = read_ahead;
	io->close = file_close;
	return 1;
}

static int __stdcall read_header(struct bink_io *io, int offset, void *to, unsigned int size)
{
	DWORD read;
	unsigned int remaining;

	lock_increment(&io->read_lock);
	wait_for_read_ahead(io);
	if (offset != -1 && io->file_position != offset) {
		SetFilePointer(io->handle, io->base_offset + offset, 0, FILE_BEGIN);
		io->file_position = offset;
	}
	ReadFile(io->handle, to, size, &read, 0);
	io->file_position += read;
	io->read_position = io->file_position;
	remaining = io->file_size - io->read_position;
	io->level_limit = remaining < io->buffer_size ? remaining : io->buffer_size;
	lock_decrement(&io->read_lock);
	return read;
}

static void throttle(struct bink_io *io, unsigned int bytes, unsigned int start);

static unsigned int __stdcall read_frame(struct bink_io *io, unsigned int frame, int offset, void *to, unsigned int size)
{
	int locked = 0;
	unsigned int total = 0;
	unsigned int start, count, wrap, read_start, end;
	DWORD read;

	if (io->read_error) {
		return 0;
	}
	start = milliseconds();
	if (offset != -1 && io->read_position != offset) {
		locked = 1;
		lock_increment(&io->read_lock);
		wait_for_read_ahead(io);
		if (offset > io->read_position && offset <= io->file_position) {
			read = offset - io->read_position;
			io->read_position = offset;
			io->buffer_free += read;
			io->buffered_bytes -= read;
			io->buffer_read += read;
			if (io->buffer_read > io->buffer_end) {
				io->buffer_read -= io->buffer_size;
			}
		} else {
			SetFilePointer(io->handle, io->base_offset + offset, 0, FILE_BEGIN);
			io->file_position = offset;
			io->read_position = offset;
			io->buffer_free = io->buffer_size;
			io->buffered_bytes = 0;
			io->buffer_read = io->buffer_start;
			io->buffer_write = io->buffer_start;
		}
	}
	for (;;) {
		if (io->buffered_bytes) {
			count = io->buffered_bytes;
			if (count > size) {
				count = size;
			}
			size -= count;
			total += count;
			io->read_position += count;
			wrap = io->buffer_end - io->buffer_read;
			if (wrap <= count) {
				memcpy(to, io->buffer_read, wrap);
				to = (unsigned char *)to + wrap;
				io->buffer_read = io->buffer_start;
				count -= wrap;
				io->buffered_bytes -= wrap;
				io->buffer_free += wrap;
				if (count) {
					memcpy(to, io->buffer_read, count);
					to = (unsigned char *)to + count;
					io->buffer_read += count;
					io->buffered_bytes -= count;
					io->buffer_free += count;
				}
			} else {
				memcpy(to, io->buffer_read, count);
				to = (unsigned char *)to + count;
				io->buffer_read += count;
				io->buffered_bytes -= count;
				io->buffer_free += count;
			}
		}
		if (size) {
			if (!locked) {
				locked = 1;
				lock_increment(&io->read_lock);
				wait_for_read_ahead(io);
				continue;
			}
			read_start = milliseconds();
			ReadFile(io->handle, to, size, &read, 0);
			if (read < size) {
				io->read_error = 1;
			}
			io->file_position += read;
			io->read_position += read;
			io->bytes_read += read;
			total += read;
			if (io->bytes_per_second) {
				throttle(io, read, read_start);
			}
			end = milliseconds();
			io->time_2c += end - read_start;
			io->read_frame_time += end - start;
		} else {
			io->read_frame_time += milliseconds() - start;
		}
		break;
	}
	read = io->file_size - io->read_position;
	io->level_limit = read < io->buffer_size ? read : io->buffer_size;
	if (io->buffered_bytes + 0x1000 > io->level_limit) {
		io->level_limit = io->buffered_bytes;
	}
	if (locked) {
		lock_decrement(&io->read_lock);
	}
	return total;
}

static void throttle(struct bink_io *io, unsigned int bytes, unsigned int start)
{
	unsigned int due, now, last;

	due = multiply_divide(bytes, 1000, io->bytes_per_second);
	now = milliseconds();
	io->time_ahead += start + (due - now);
	while (io->time_ahead > 0) {
		do {
			Sleep(1);
			last = milliseconds();
		} while ((int)(last - now) < io->time_ahead);
		io->time_ahead += now - last;
		now = last;
	}
}

static unsigned int __stdcall round_buffer_size(struct bink_io *io, unsigned int size)
{
	lock_increment(&io->read_lock);
	wait_for_read_ahead(io);
	lock_decrement(&io->read_lock);
	return (size + 4095) / 4096 * 4096;
}

static void __stdcall set_buffer(struct bink_io *io, void *buffer, unsigned int size, unsigned int file_size, int bytes_per_second)
{
	lock_increment(&io->read_lock);
	wait_for_read_ahead(io);
	size = size / 4096 * 4096;
	io->buffer_start = (unsigned char *)buffer;
	io->buffer_read = (unsigned char *)buffer;
	io->buffer_write = (unsigned char *)buffer;
	io->buffer_end = (unsigned char *)buffer + size;
	io->buffer_size = size;
	io->buffer_free = size;
	io->buffered_bytes = 0;
	io->file_size = file_size;
	io->bytes_per_second = bytes_per_second;
	lock_decrement(&io->read_lock);
}

static void __stdcall file_close(struct bink_io *io)
{
	lock_increment(&io->read_lock);
	wait_for_read_ahead(io);
	if (!io->borrowed_handle) {
		CloseHandle(io->handle);
	}
	lock_decrement(&io->read_lock);
}

static int __stdcall read_ahead(struct bink_io *io)
{
	int busy = 0;
	DWORD read = 0;
	int was_busy;
	unsigned int remaining, time;

	was_busy = io->busy;
	if (io->read_error) {
		return 0;
	}
	lock_increment(&io->ahead_lock);
	lock_increment(&io->read_lock);
	if (io->ahead_lock == 1 && io->read_lock == 1) {
		remaining = io->file_size - io->file_position;
		if (io->buffer_free >= 0x1000 && remaining >= 0x1000) {
			time = milliseconds();
			io->reading = 1;
			ReadFile(io->handle, io->buffer_write, 0x1000, &read, 0);
			io->reading = 0;
			if (read < 0x1000) {
				io->read_error = 1;
			}
			io->bytes_read += read;
			io->file_position += read;
			io->buffer_write += read;
			if (io->buffer_write >= io->buffer_end) {
				io->buffer_write = io->buffer_start;
			}
			io->buffer_free -= read;
			io->buffered_bytes += read;
			if (io->buffered_bytes > io->most_buffered) {
				io->most_buffered = io->buffered_bytes;
			}
			if (io->bytes_per_second) {
				throttle(io, read, time);
			}
			time = milliseconds() - time;
			io->time_2c += time;
			if (!was_busy && !io->busy) {
				io->read_free_time += time;
			} else {
				io->read_busy_time += time;
			}
		} else {
			io->level_limit = io->buffered_bytes;
		}
	} else {
		busy = 1;
		read = (DWORD)-1;
	}
	lock_decrement(&io->read_lock);
	lock_decrement(&io->ahead_lock);
	if (busy) {
		Sleep(1);
	}
	return read;
}
