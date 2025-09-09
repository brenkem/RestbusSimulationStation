// NAME: Sequenz Counter +1

#include <liblib.h>

int8_t func0(uint8_t order, uint16_t start, uint16_t length, uint8_t mtu, struct canfd_frame *cf)
{
/*	uint64_t value=get_signal(order, start, length, cf->data);
	value++;
	set_signal(order, start, length, cf->data, value);
*/
	set_signal(order, start, length, cf->data, (get_signal(order, start, length, cf->data)+1));

	return 0;
}
