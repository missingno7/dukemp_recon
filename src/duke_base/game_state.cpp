// State of the player, of the finished parts and of saved games. File name and all names are ours.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "game/game_state.h"
#include "game/game_process.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"

#define V_FILE_BLOCK 0x4000

// Places in a saved game.
enum {
	SAVE_POS_PICTURE = 0x20710,
	SAVE_POS_FLAG = 0x2870f,
	SAVE_POS_SLOT1 = 0x28710,
	SAVE_POS_SLOT2 = 0x328710
};

static const int save_version = 3;
static const int scramble_key[12] = { 45, 120, 34, 67, 78, 12, 243, 27, 105, 88, 33, 99 };
static const char save_magic[3] = "MZ";

// Pairs of property and RESULT_...
static const char *result_names[] = {
	"nukecount", (const char *)RESULT_NUKES,
	"secretcount", (const char *)RESULT_1,
	"killcount", (const char *)RESULT_KILLS,
	0
};
int weapon_ammo[8];
int weapon_shot_ammo[8];	// stands among the variables of this file

player_stats_t::player_stats_t()
{
	memset(this, 0, sizeof(*this));
}

player_stats_t::~player_stats_t()
{
}

player_stats_t &player_stats_t::operator=(const player_stats_t &s)
{
	memcpy(this, &s, sizeof(*this));
	return *this;
}

void player_stats_t::init(int skill, int, int)
{
	memset(this, 0, sizeof(*this));
	have_weapon[0] = true;
	ammo[0] = 25;
	max_health = 100.0f;
	max_ammo[0] = 200.0f;
	max_ammo[1] = 50.0f;
	max_ammo[2] = 400.0f;
	restart(skill);
}

void player_stats_t::restart(int skill)
{
	field_14a = true;
	health = (short)max_health;
	field_14c = 0;
	field_154 = 0;
	for (int i = 0; i < AMMO_COUNT; i++) {
		bool found = false;
		for (int j = 0; j < 8; j++) {
			if (have_weapon[j] && weapon_ammo[j] == i)
				found = true;
		}
		if (found)
			ammo[i] = ammo_pack[i] > ammo[i] ? ammo_pack[i] : ammo[i];
	}
	memset(power, 0, sizeof(power));
}

void player_stats_t::take_equipment(const player_stats_t &s)
{
	int i;

	for (i = 0; i < WEAPON_COUNT; i++)
		have_weapon[i] |= s.have_weapon[i];
	for (i = 0; i < AMMO_COUNT; i++)
		ammo[i] = ammo[i] > s.ammo[i] ? ammo[i] : s.ammo[i];
	max_health = s.max_health;
	max_ammo[0] = s.max_ammo[0];
	max_ammo[1] = s.max_ammo[1];
	max_ammo[2] = s.max_ammo[2];
	weapon = s.weapon;
}

void player_stats_t::take_best(player_stats_t &s)
{
	int i;

	weapon = s.weapon;
	for (i = 0; i < WEAPON_COUNT; i++)
		have_weapon[i] |= s.have_weapon[i];
	for (i = 0; i < AMMO_COUNT; i++)
		ammo[i] = ammo[i] > s.ammo[i] ? ammo[i] : s.ammo[i];
	nukes = V_MAX(nukes, s.nukes);
	kills = V_MAX(kills, s.kills);
	secrets = V_MAX(secrets, s.secrets);
	max_health = V_MAX(max_health, s.max_health);
	max_ammo[0] = V_MAX(max_ammo[0], s.max_ammo[0]);
	max_ammo[1] = V_MAX(max_ammo[1], s.max_ammo[1]);
	max_ammo[2] = V_MAX(max_ammo[2], s.max_ammo[2]);
	if (time == 0.0f)
		time = s.time;
	if (s.time == 0.0f)
		s.time = time;
	time = V_MIN(time, s.time);
}

void player_stats_t::clear_results(int)
{
	nukes = 0.0f;
	secrets = 0.0f;
	kills = 0.0f;
	bombs = 0.0f;
	time = 0.0f;
	counted_nukes = 0.0f;
	field_70 = 0.0f;
	field_74 = 0.0f;
	memset(keys, 0, sizeof(keys));
}

game_state_t &game_state_t::operator=(const game_state_t &s)
{
	memcpy(this, &s, 0x2b8);
	stats = s.stats;
	field_22278 = s.field_22278;
	field_22530 = s.field_22530;
	for (int i = 0; i < SKILL_COUNT; i++)
		for (int j = 0; j < EPISODE_COUNT; j++)
			for (int k = 0; k < PART_COUNT; k++)
				results[i][j][k] = s.results[i][j][k];
	memcpy(picture, s.picture, sizeof(picture));
	return *this;
}

void game_state_t::reset(int skill)
{
	name[0] = '\0';
	difficulty = skill;
	field_2a770 = false;
	memset(&field_1b8, 0, 256);
	memset(unk_24, 0, sizeof(unk_24));
	memset(finished, 0, sizeof(finished));
	checkpoint_map[0] = '\0';
	checkpoint_name[0] = '\0';
	checkpoint_track = -1;
	memset(kill_counts, 0, sizeof(kill_counts));
	memset(field_2a6f0, 0, sizeof(field_2a6f0));
	memset(kill_times, 0, sizeof(field_2a6f0));	// more than the array
	stats.init(skill, 0, 0);
	field_22278.init(skill, 0, 0);
	field_22530.init(skill, 0, 0);
	for (int i = 0; i < SKILL_COUNT; i++)
		for (int j = 0; j < EPISODE_COUNT; j++)
			for (int k = 0; k < PART_COUNT; k++)
				results[i][j][k].init(i, 0, 0);
	sprintf(picture, "%s/game_cur.bmp", map_dir);
	field_2a774 = -1;
	unk_2a778 = false;
}

bool game_state_t::save(int what)
{
	char path[64];
	bool ok = false;

	if (!name[0])
		return false;
	void *f = vfs_open(save_dir, 0, 0666);
	if (!f)
		vfs_mkdir(save_dir, 0777);
	else
		vfs_close(f);
	sprintf(path, "%s/%s.sav", save_dir, name);
	strlwr(path);
	f = vfs_open(path, 1, 0666);
	if (!f)
		f = vfs_open(path, 0x101, 0666);
	if (f) {
		ok = write(f, what);
		vfs_close(f);
	}
	return ok;
}

bool game_state_t::load(int what)
{
	char path[64];
	bool ok = false;

	if (!name[0])
		return false;
	sprintf(path, "%s/%s.sav", save_dir, name);
	strlwr(path);
	void *f = vfs_open(path, 0, 0666);
	if (f) {
		ok = read(f, what);
		vfs_close(f);
	}
	return ok;
}

bool game_state_t::write(void *file, int what)
{
	int i, j, k;
	game_state_t copy;
	unsigned int size = 0;
	const char *skipped[] = { "sky", "stat", "intro", 0 };

	memcpy(&copy, this, sizeof(copy));
	vfs_write(file, &save_version, sizeof(save_version));
	scramble(&copy, 0x2b8);
	scramble(&copy.field_22278, 0x148);
	scramble(&copy.stats, 0x148);
	scramble(&copy.field_22530, 0x148);
	for (i = 0; i < SKILL_COUNT; i++)
		for (j = 0; j < EPISODE_COUNT; j++)
			for (k = 0; k < PART_COUNT; k++)
				scramble(&copy.results[i][j][k], 0x148);
	vfs_write(file, &copy, 0x2b8);
	vfs_write(file, &copy.field_22278, 0x148);
	vfs_write(file, &copy.stats, 0x148);
	vfs_write(file, &copy.field_22530, 0x148);
	for (i = 0; i < SKILL_COUNT; i++)
		for (j = 0; j < EPISODE_COUNT; j++)
			for (k = 0; k < PART_COUNT; k++)
				vfs_write(file, &copy.results[i][j][k], 0x148);

	if (what & SAVE_PICTURE) {
		vfs_seek(file, SAVE_POS_PICTURE, 0);
		void *source = vfs_open(picture, 0, 0666);
		if (source) {
			struct _stat st;
			char block[V_FILE_BLOCK];
			vfs_fstat(source, &st);
			size = st.st_size;
			vfs_write(file, &size, sizeof(size));
			while (size > 0) {
				int n = vfs_read(source, block, size < V_FILE_BLOCK ? size : V_FILE_BLOCK);
				size -= n;
				vfs_write(file, block, n);
			}
			vfs_close(source);
		} else {
			size = 0;
			vfs_write(file, &size, size);
		}
	}
	if (what & SAVE_SLOT1) {
		vfs_seek(file, SAVE_POS_SLOT1, 0);
	} else if (what & SAVE_SLOT2) {
		vfs_seek(file, SAVE_POS_SLOT2, 0);
		unk_2a778 = true;
	}
	if (what & (SAVE_SLOT1 | SAVE_SLOT2)) {
		vfs_write(file, save_magic, sizeof(save_magic));
		vfs_write(file, &state_version, sizeof(state_version));
		vfs_write(file, checkpoint_map, sizeof(checkpoint_map));
		vfs_write(file, checkpoint_name, sizeof(checkpoint_name));
		vfs_write(file, &checkpoint_track, sizeof(checkpoint_track));
		vfs_write(file, &difficulty, sizeof(difficulty));
		vfs_write(file, &copy.field_22278, 0x148);

		game_base_proc_t *game = game_module->game;
		size = game->maps.get_count();
		vfs_write(file, &size, sizeof(size));
		for (vptrlist_t::node_t *node = game_module->get_game()->maps.get_first(); node; node = game_module->game->maps.get_next(node)) {
			const char *map = ((entity_proc_t *)vptrlist_t::get_ptr(node))->name;
			size = strlen(map) + 1;
			for (const char **skip = skipped; skip && *skip; skip++) {
				if (strstr(map, *skip))
					size = 0;
			}
			vfs_write(file, &size, sizeof(size));
			vfs_write(file, map, size);
		}

		void *dir = vfs_open(map_dir, 0, 0666);
		if (dir) {
			char names[5000];
			char path[256];
			int count = vfs_read(dir, names, sizeof(names) - 1);
			vfs_close(dir);
			if (count > 0) {
				char *s = names;
				while (s - names < count) {
					int j = strlen(s);
					if (j >= 4 && !stricmp(s + j - 4, ".msv")) {
						sprintf(path, "%s/%s", map_dir, s);
						void *map = vfs_open(path, 0, 0666);
						if (map) {
							write_map(file, map, s);
							vfs_close(map);
						}
					}
					s += j + 1;
				}
			}
		}
		size = 0;
		vfs_write(file, &size, sizeof(size));
	}
	if (what) {
		vfs_seek(file, SAVE_POS_FLAG, 0);
		vfs_write(file, &unk_2a778, sizeof(unk_2a778));
	}
	return true;
}

bool game_state_t::read(void *file, int what)
{
	int i, j, k;
	unsigned int count = 0;
	unsigned int size = 0;
	void *target = 0;
	int version;
	char magic[sizeof(save_magic)];

	vfs_read(file, &version, sizeof(version));
	vfs_read(file, this, 0x2b8);
	vfs_read(file, &field_22278, 0x148);
	vfs_read(file, &stats, 0x148);
	vfs_read(file, &field_22530, 0x148);
	for (i = 0; i < SKILL_COUNT; i++)
		for (j = 0; j < EPISODE_COUNT; j++)
			for (k = 0; k < PART_COUNT; k++)
				vfs_read(file, &results[i][j][k], 0x148);
	scramble(this, 0x2b8);
	scramble(&field_22278, 0x148);
	scramble(&stats, 0x148);
	scramble(&field_22530, 0x148);
	for (i = 0; i < SKILL_COUNT; i++)
		for (j = 0; j < EPISODE_COUNT; j++)
			for (k = 0; k < PART_COUNT; k++)
				scramble(&results[i][j][k], 0x148);

	if ((what & SAVE_PICTURE) && picture[0]) {
		char block[V_FILE_BLOCK];
		vfs_seek(file, SAVE_POS_PICTURE, 0);
		if (picture[0])
			target = vfs_open(picture, 0x101, 0666);
		vfs_read(file, &size, sizeof(size));
		while (size > 0 && size + SAVE_POS_PICTURE <= SAVE_POS_SLOT1) {
			int n = vfs_read(file, block, size < V_FILE_BLOCK ? size : V_FILE_BLOCK);
			size -= n;
			if (target)
				vfs_write(target, block, n);
		}
		if (target)
			vfs_close(target);
	}
	if (what) {
		vfs_seek(file, SAVE_POS_FLAG, 0);
		vfs_read(file, &unk_2a778, sizeof(unk_2a778));
	}
	if (what & SAVE_SLOT1)
		vfs_seek(file, SAVE_POS_SLOT1, 0);
	else if (what & SAVE_SLOT2)
		vfs_seek(file, SAVE_POS_SLOT2, 0);
	if (what & (SAVE_SLOT1 | SAVE_SLOT2)) {
		remove_maps(0);
		if (vfs_read(file, magic, sizeof(magic)) == sizeof(save_magic) && !strcmp(magic, save_magic)) {
			vfs_read(file, &size, sizeof(size));
			if (size == state_version) {
				vfs_read(file, checkpoint_map, sizeof(checkpoint_map));
				vfs_read(file, checkpoint_name, sizeof(checkpoint_name));
				vfs_read(file, &checkpoint_track, sizeof(checkpoint_track));
				vfs_read(file, &difficulty, sizeof(difficulty));
				vfs_read(file, &field_22278, 0x148);
				scramble(&field_22278, 0x148);
				if (version >= 3) {
					char *maps = game_module->game->kept_maps;
					vfs_read(file, &count, sizeof(count));
					while (count-- > 0) {
						vfs_read(file, &size, sizeof(size));
						vfs_read(file, maps, size);
						maps += size;
					}
					*maps = '\0';
				}
				while (read_map(map_dir, file))
					;
				return true;
			}
		}
		return false;
	}
	return true;
}

bool game_state_t::write_map(void *file, void *source, const char *name)
{
	int length = strlen(name);
	struct _stat st;
	char block[V_FILE_BLOCK];
	int n;

	vfs_write(file, &length, sizeof(length));
	vfs_write(file, name, length);
	vfs_fstat(source, &st);
	vfs_write(file, &st.st_size, sizeof(st.st_size));
	while ((n = vfs_read(source, block, sizeof(block))) != 0)
		vfs_write(file, block, n);
	return true;
}

bool game_state_t::read_map(const char *dir, void *file)
{
	unsigned int length;
	struct _stat st;
	char name[256];
	char path[256];
	char block[V_FILE_BLOCK];

	if (!vfs_read(file, &length, sizeof(length)) || length <= 0 || length >= sizeof(name))
		return false;
	vfs_read(file, name, length);
	vfs_read(file, &st.st_size, sizeof(st.st_size));
	name[length] = '\0';
	sprintf(path, "%s/%s", dir, name);
	void *map = vfs_open(path, 0x101, 0666);
	if (map) {
		int n;
		while ((n = vfs_read(file, block, (unsigned int)st.st_size > V_FILE_BLOCK ? V_FILE_BLOCK : st.st_size)) != 0) {
			vfs_write(map, block, n);
			st.st_size -= n;
		}
		vfs_close(map);
	}
	return true;
}

// Deletes the saved maps (*.msv) except those whose names begin with keep.
bool game_state_t::remove_maps(char *keep)
{
	bool ok = true;
	int keep_length = keep ? strlen(keep) : 0;

	if (keep)
		strlwr(keep);

	void *dir = vfs_open(map_dir, 0, 0666);

	if (dir) {
		char path[64];
		char names[1024];
		int count = vfs_read(dir, names, sizeof(names) - 1);

		vfs_close(dir);
		if (count > 0) {
			char *s = names;

			while (s - names < count) {
				int length = strlen(s);

				strlwr(s);
				if (length >= 4 && !stricmp(s + length - 4, ".msv")) {
					if (!keep_length || length < keep_length || strncmp(s, keep, keep_length)) {
						sprintf(path, "%s/%s", map_dir, s);
						if (vfs_unlink(path) == -1)
							ok = false;
					}
				}
				s += length + 1;
			}
		}
	}
	return ok;
}

void game_state_t::scramble(void *data, unsigned int size)
{
	for (char *p = (char *)data + size - 1; p >= (char *)data; p--)
		*p ^= scramble_key[(p - (char *)data) % 12];
}

void game_state_t::get_next_part(int *next_episode, int *next_part, int episode, int part)
{
	int i;
	int e = episode;
	int p = part;
	def_pool_t *episodes = game_module->sub_e6d10(DEF_EPISODES);

	if (episodes) {
		if (episode < 0) {
			for (i = 0; i < EPISODE_COUNT; i++) {
				if (finished[difficulty][i][0])
					e = i;
			}
		}
		if (part < 0 && e > -1) {
			for (i = 0; i < PART_COUNT; i++) {
				if (finished[difficulty][e][i])
					p = i;
			}
		}
		p++;
		if (e == -1)
			e = 0;
		if (p > -1) {
			def_obj_t *def = episodes->find("episode", e);
			if (def && def->get_int("partcount", -1) < p + 1) {
				if (episodes->find("episode", e + 1)) {
					p = 0;
					e++;
				}
			}
		}
		if (next_episode)
			*next_episode = e;
		if (next_part)
			*next_part = p;
	}
}

void game_state_t::get_current_part(int *current_episode, int *current_part, int episode, int part)
{
	int e = episode;
	int p = part;
	def_pool_t *episodes = game_module->sub_e6d10(DEF_EPISODES);

	if (episodes) {
		int next_episode, next_part;
		get_next_part(&next_episode, &next_part, -1, -1);
		if (episode < 0)
			e = next_episode;
		if (part < 0)
			p = next_part;
		p--;
		if (p < 0) {
			e--;
			def_obj_t *def = episodes->find("episode", e);
			if (def)
				p = def->get_int("partcount", -1) - 1;
		}
		if (current_episode)
			*current_episode = e;
		if (current_part)
			*current_part = p;
	}
}

float game_state_t::get_total(int result, int skill, float *possible)
{
	float total = 0.0f;
	const char *key = 0;
	int i;

	for (i = 0; i < EPISODE_COUNT; i++)
		for (int j = 0; j < PART_COUNT; j++)
			total += (&results[skill][i][j].nukes)[result];
	if (possible) {
		def_pool_t *episodes = game_module->sub_e6d10(DEF_EPISODES);
		if (episodes) {
			*possible = 0.0f;
			for (i = 0; result_names[i] && !key; i += 2) {
				if ((int)result_names[i + 1] == result)
					key = result_names[i];
			}
			if (key) {
				int episode = 0;
				def_obj_t *def;
				while ((def = episodes->find("episode", episode++)) != 0) {
					for (int j = 0; j < def->get_int("partcount", -1); j++) {
						*possible += def->get_real(key, j);
						if (result == RESULT_KILLS) {
							char extra[256];
							sprintf(extra, "extrakills%02d", j);
							*possible += def->get_real(extra, difficulty);
						}
					}
				}
			}
		}
	}
	return total;
}

bool game_state_t::is_finished(int skill)
{
	bool all = true;
	def_pool_t *episodes = game_module->sub_e6d10(DEF_EPISODES);

	if (episodes) {
		def_obj_t *def;
		for (int i = 0; (def = episodes->find("episode", i)) != 0; i++) {
			for (int j = 0; j < def->get_int("partcount", -1); j++)
				all &= finished[skill][i][j];
		}
	}
	return all;
}

bool game_state_t::is_started(int skill)
{
	bool any = false;
	def_pool_t *episodes = game_module->sub_e6d10(DEF_EPISODES);

	if (episodes) {
		def_obj_t *def;
		for (int i = 0; !any && (def = episodes->find("episode", i)) != 0; i++) {
			for (int j = 0; j < def->get_int("partcount", -1); j++)
				any |= finished[skill][i][j];
		}
	}
	return any;
}

bool game_state_t::is_skill_open(int skill)
{
	if (skill == difficulty || is_finished(0) || is_finished(1) || is_finished(2))
		return true;
	return false;
}

delay_list_t::delay_list_t()
{
	initialized = false;
}

delay_list_t::~delay_list_t()
{
	for (vptrlist_t::node_t *node = list.get_first(); node; node = list.get_next(node))
		mem_sys_free(vptrlist_t::get_ptr(node));
	list.remove_all();
}

void delay_list_t::init(float delay)
{
	if (!initialized) {
		this->delay = delay;
		list.init_mm(8, &game_module->mm);
		initialized = true;
	}
}

void delay_list_t::add(const char *name, float time)
{
	unsigned char check = game_module->sub_e7720(name);

	if (initialized) {
		entry_t *entry = (entry_t *)mem_sys_alloc(sizeof(entry_t));
		entry->time = time;
		entry->check = check;
		list.append(entry);
	}
}

void delay_list_t::remove(const char *name)
{
	unsigned char check = game_module->sub_e7720(name);

	if (initialized) {
		for (vptrlist_t::node_t *node = list.get_first(); node; node = list.get_next(node)) {
			entry_t *entry = (entry_t *)vptrlist_t::get_ptr(node);
			if (entry->check == check) {
				mem_sys_free(entry);
				list.remove_pos(node);
				return;
			}
		}
	}
}

bool delay_list_t::expired(const char *name, float time)
{
	unsigned char check = game_module->sub_e7720(name);
	float passed = 99999.0f;

	if (!initialized)
		return false;
	for (vptrlist_t::node_t *node = list.get_first(); node; node = list.get_next(node)) {
		entry_t *entry = (entry_t *)vptrlist_t::get_ptr(node);
		if (entry->check == check) {
			float t = time - entry->time;
			passed = V_MIN(passed, t);
		}
	}
	if (passed <= delay)
		return false;
	return true;
}
