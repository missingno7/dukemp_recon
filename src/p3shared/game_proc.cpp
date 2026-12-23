// Process of a game module.
#define P3_API __declspec(dllexport)
#include "p3/p3_process.h"
#include "heap.h"

game_proc_t::game_proc_t()
{
}

server_t *game_proc_t::world_alloc(const char *)
{
	return 0;
}

void game_proc_t::world_free(server_t *)
{
}
