// The generator of the Microsoft C library with its own state.
#define P3_API __declspec(dllexport)

class randomizer_t {  // class key unknown; field name inferred
	int value;  // 0x4
public:
	P3_API randomizer_t();
	P3_API virtual void seed(unsigned int);  // vslot 0
	P3_API virtual float rand();  // vslot 1
};

randomizer_t::randomizer_t()
{
	value = 1;
}

void randomizer_t::seed(unsigned int n)
{
	value = n;
}

float randomizer_t::rand()
{
	value = value * 214013 + 2531011;
	int n = (value >> 16) & 0x7fff;
	float r = n;
	return r * (1.0f / 32767.0f);
}
