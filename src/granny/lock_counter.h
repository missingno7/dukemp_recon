/* Inline assembly of the original, the same in Granny's own code and in the Bink part (config/assembly.json has the evidence). Names ours;
   that both used one text is not proven. */
#ifndef LOCK_COUNTER_H
#define LOCK_COUNTER_H

static __inline void lock_increment(long volatile *counter)
{
	__asm {
		mov eax, counter
		lock inc [eax]
	}
}

static __inline void lock_decrement(long volatile *counter)
{
	__asm {
		mov eax, counter
		lock dec [eax]
	}
}

#endif
