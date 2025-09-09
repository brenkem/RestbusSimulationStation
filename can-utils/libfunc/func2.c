// NAME: sqc plus2
// user function: "sqc plus2"

#include <liblib.h>
// add librarys here
//#include <>

int8_t func2(uint8_t order, uint16_t start, uint16_t length, uint8_t mtu, struct canfd_frame *cf)
{
	// init variables here
	//uint64_t max = (1<<length)-1;					// maxumal value based on the signal length
	uint64_t value=get_signal(order, start, length, cf->data);	// get selected signal from frame

	// figure out if cf is a Classical CAN or a CAN FD frame
	//if (mtu == CAN_MTU) { /* Classical CAN */ }
	//else if (mtu == CANFD_MTU) { /* CAN FD */ }
	//else { /* ERROR */ }

	// enter your code here
	value += 2;

	set_signal(order, start, length, cf->data, value);	// save computed signal value in frame

	return 0;
}
