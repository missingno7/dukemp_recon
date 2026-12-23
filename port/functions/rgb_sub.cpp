// unit: src/p3shared/rgb.cpp
// replaces: unsigned long rgb_sub(unsigned long a, unsigned long b)
// PSUBUSB: every byte is subtracted and stops at 0.
unsigned long rgb_sub(unsigned long a, unsigned long b)
{
	unsigned long r = 0;
	for (int i = 0; i < 32; i += 8) {
		unsigned long x = (a >> i) & 0xff, y = (b >> i) & 0xff;
		r |= (x > y ? x - y : 0) << i;
	}
	return r;
}
