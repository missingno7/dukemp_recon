// MakeTables, in src/granny/s3_decoder.cpp as the decoders call it: 53 bytes. The loop over -255..-1 gets a second counter for -Index (282 against 278 bytes).
// Also tried: abs, an inline Negate by value and by reference, one loop from -255 to 255 with if or ?: (278 bytes with if/else, but 48 differ: other code).
// Tried: 25 spellings of the loop and of the counter; tools/search.py gives 278 equal bytes only with the counter as an element of an array int32 [2], which no programmer writes: the
// original counter is one the compiler does not strength-reduce.
static void MakeTables()                                         // 0x30e70
{
	if (!TablesMade) {
		TablesMade = 1;
		int32 Index;
		for (Index = 0; Index < 16; ++Index) {
			int32 Value = Index * 255 / 15;
			Alpha4[Index] = Value;
			Alpha4High[Index] = Value << 24;
		}
		for (Index = 0; Index < 32; ++Index) {
			int32 Value = Index * 255 / 31;
			Red5[Index] = Value << 16;
			Blue5[Index] = Value;
		}
		for (Index = 0; Index < 64; ++Index) {
			Green6[Index] = (Index * 255 / 63) << 8;
		}
		for (Index = 0; Index < 256; ++Index) {
			Third[Index] = Index / 3;
		}
		for (Index = -255; Index < 0; ++Index) {
			Absolute[Index & 511] = -Index;
		}
		for (; Index < 256; ++Index) {
			Absolute[Index & 511] = Index;
		}
	}
}
