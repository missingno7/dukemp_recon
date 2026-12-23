// unit: src/p3shared/rgb.cpp
// replaces: unsigned long rgb_scale(unsigned long a, unsigned long b)
// PMULLW of the bytes, upper half of every product.
unsigned long rgb_scale(unsigned long a, unsigned long b)
{
	unsigned long r = 0;
	for (int i = 0; i < 32; i += 8)
		r |= ((((a >> i) & 0xff) * ((b >> i) & 0xff)) >> 8) << i;
	return r;
}
