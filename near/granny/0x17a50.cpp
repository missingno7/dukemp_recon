// 0x17a50 NextFrame: 9 bytes differ; the original keeps the number in eax across the store of the flag (mov, inc, mov byte, mov), ours is inc [mem]. Tried ++, = + 1.

extern uint32 FrameNumber;                                       // 0x75ee4, skeletons update once for each number
extern bool field_75ee8;

void NextFrame()
{
	FrameNumber = FrameNumber + 1;
	field_75ee8 = false;
}
