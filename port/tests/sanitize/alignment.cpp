// Reports each place that reads or writes memory at an address that the type does not allow (-fsanitize=alignment, toolchain-align.cmake beside this file). A PC does not mind;
// an ARMv7 processor stops the program when such a place is a floating-point number or several words at once. Once per place, to stderr.
#include <stdio.h>

struct place_t { const char *file; unsigned int line, column; };
struct type_t { unsigned short kind, info; char name[1]; };
struct mismatch_t { place_t place; const type_t *type; unsigned char log_alignment, access; };

extern "C" void __ubsan_handle_type_mismatch_v1(mismatch_t *d, size_t address)
{
	static const char *const what[] = { "read", "write", "reference", "member", "member call", "constructor", "cast", "cast", "cast", "cast", "", "" };
	unsigned int column = d->place.column;
	if (column == ~0u || !address)
		return;
	d->place.column = ~0u;
	fprintf(stderr, "MISALIGNED %s:%u:%u: %s of %s, wants %u, is at %u\n", d->place.file, d->place.line, column, d->access < 12 ? what[d->access] : "?", d->type->name,
		1u << d->log_alignment, (unsigned int)(address & 15));
	fflush(stderr);
}
extern "C" void __ubsan_handle_alignment_assumption(void *, size_t, size_t, size_t) {}
