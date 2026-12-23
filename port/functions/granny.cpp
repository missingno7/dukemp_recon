// unit: src/granny/lock_counter.h
// replaces: static __inline void lock_increment(long volatile *counter)
// Port: the inline assembly of the original (lock inc, lock dec, mul and div, fistp, rdtsc, rep stos) in C.
static __inline void lock_increment(long volatile *counter)
{
	__sync_fetch_and_add(counter, 1);
}
// unit: src/granny/lock_counter.h
// replaces: static __inline void lock_decrement(long volatile *counter)
static __inline void lock_decrement(long volatile *counter)
{
	__sync_fetch_and_sub(counter, 1);
}
// unit: src/granny/bink/bink_assembly.h
// replaces: static __inline unsigned int multiply_divide(unsigned int value, unsigned int multiplier, unsigned int divisor)
static __inline unsigned int multiply_divide(unsigned int value, unsigned int multiplier, unsigned int divisor)
{
	return (unsigned int)((unsigned long long)value * multiplier / divisor);
}
// unit: src/granny/text.cpp
// replaces: int32 TextToInteger(char const *Text)
// Port: rounds to the nearest number, a half to the even one, and gives the smallest number for a value that does not fit, as fistp does.
int32 TextToInteger(char const *Text)
{
	real64 Value = TextToReal(Text, false);
	if (!(Value >= -2147483648.5 && Value < 2147483647.5))
		return -2147483647 - 1;
	return (int32)rint(Value);
}
// unit: src/granny/bink/bink_blit_assembly.c
// replaces: unsigned int choose_lead(unsigned int head, unsigned int odd)    /* 0x47f00 */
// Port: the way of the original without a time stamp counter (test_time_stamp in port/granny/bink_assembler.c). It never asks for a measurement (bit 4 of the state) then.
unsigned int choose_lead(unsigned int head, unsigned int odd)
{
	if (!blit_no_tuning && head != odd)
		return head;
	return *blit_state & 2 ? odd : head;
}

// unit: src/granny/bink/bink_blit_assembly.c
// replaces: void measure_lead(void)                                          /* 0x47f50 */
// Port: does nothing unless choose_lead has asked for a measurement.
void measure_lead(void)
{
}

// unit: near/bink/bink_read.c
// replaces: static __inline void fill_words(short *to, short value, unsigned int count)
static __inline void fill_words(short *to, short value, unsigned int count)
{
	while (count--)
		*to++ = value;
}
