// unit: src/p3shared/rgb.cpp
// replaces: unsigned long rgb_add(unsigned long a, unsigned long b)
// PADDUSB: every byte is added and stops at 255.
unsigned long rgb_add(unsigned long a, unsigned long b)
{
	unsigned long r = 0;
	for (int i = 0; i < 32; i += 8) {
		unsigned long n = ((a >> i) & 0xff) + ((b >> i) & 0xff);
		r |= (n > 0xff ? 0xff : n) << i;
	}
	return r;
}
