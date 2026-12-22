#define P3_API __declspec(dllexport)
#define CVAR_CPP
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/if_vfs.h"

void cvar_t::reset()
{
	name[0] = '\0';
	text[0] = '\0';
	def_text[0] = '\0';
	value = text;
	def_value = def_text;
	callback = NULL;
	read_only = false;
	unk_6a = false;
	unk_68 = true;
	changed = false;
	unk_71 = false;
	unk_6c = 0;
	target = NULL;
	source = NULL;
	unk_c4 = 0;
	unk_c8 = 0;
}

void cvar_t::print()
{
	if (is_read_only())
		message("\"%s\" is:\"%s\"", name, get_value());
	else
		message("\"%s\" is:\"%s\" default:\"%s\"", name, get_value(), get_default());
}

bool cvar_t::set(const char *s)
{
	if (!is_read_only()) {
		if (target)
			target->set(s);
		else if (!callback || callback(this, s)) {
			changed = true;
			v_strncpy0(text, s, 64);
		}
		return true;
	}
	warning("<cvar> %s is read only", name);
	return false;
}

bool cvar_t::ptr(const char *s)
{
	value = s;
	def_value = s;
	read_only = true;
	changed = true;
	return true;
}

inline const char *cvar_t::get_value()
{
	return target ? target->get_value() : read_only ? def_value : value;
}

void cvar_t::set_default()
{
	if (target)
		target->set_default();
	else
		set(get_default());
}

inline const char *cvar_t::get_default()
{
	return target ? target->get_default() : def_value;
}

bool cvar_t::store(void *file)
{
	char buf[0x100];
	v_snprintf(buf, sizeof(buf), "uset %s \"%s\"\r\n", name, value);
	vfs_write(file, buf, strlen(buf));
	return true;
}

void cvar_t::unlink()
{
	if (target)
		target->source = NULL;
	target = NULL;
}

void cvar_t::link(cvar_t *v)
{
	target = v;
	v->source = this;
}

bool cvar_t::is_read_only()
{
	return target ? target->read_only : read_only;
}
