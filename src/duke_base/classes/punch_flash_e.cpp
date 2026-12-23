// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/punch_flash_e.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"

const char *classname_punch_flash = "punch_flash";

punch_flash_e::punch_flash_e()
{
	type |= 0x200000;
	shader = 0;
	sound = 0;
	played = false;
}

punch_flash_e::~punch_flash_e()
{
}

void punch_flash_e::set_sound(const char *name)
{
	if (sound)
		snd_delete(sound);
	sound = snd_new(name, 1, server);
}

void punch_flash_e::init()
{
	object_e::init();
	shader = mm_precache("shaders/effects/punch_flash.shd");
	set_transforms_dirty();
	sprite.size = 0.4f;
	sprite.color = 0xffffffff;
	sprite.rotation = (float)(rand() % 360);
	sprite.uv0.set(0.0f, 0.0f);
	sprite.uv1.set(1.0f, 1.0f);
	if (!sound)
		set_sound("sounds/e01/weap/kick.ogg");
}

void punch_flash_e::destroy()
{
	entity_t::destroy();
	ci_dec_refs(shader);
	if (sound) {
		snd_delete(sound);
	}
	sound = 0;
}

void punch_flash_e::c_handler()
{
	entity_t::c_handler();
	if (sound && !played) {
		update_transforms();
		snd_position(sound, get_world_pos());
		snd_play(sound);
		played = true;
	}
	if (sprite.size < 0.3f && (!sound || !snd_playing(sound)) && !replicated)
		srv_kill(server, this);
	sprite.size = V_MAX(0.0f, sprite.size - (float)server->loc_tdelta * 2.5f);
}

void punch_flash_e::draw(const vec3_t &camera)
{
	vec3_t pos = get_world_pos();
	entity_t::draw(camera);
	if (shader && sprite.size >= 0.3f && rend_sphere_visible(pos, 50.0f)) {
		rend_get_camera(&sprite.pos);
		sprite.pos = sprite.pos - get_world_pos();
		sprite.pos.normalize();
		sprite.pos *= 50.0f;
		sprite.pos += get_world_pos();
		rend_sprite(shader, pos, 50.0f, 1, &sprite, 1.0f, 1.0f, 0, -1.0f);
	}
}
