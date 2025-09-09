#include <liblib.h>
#include "function_list.h"
#include "function_array.c"

// returns the number of installed userfunctions
int numbers_of_functions()
{
	return ( sizeof(functions)/sizeof(void *) );
}

// calculate a value based on the selected user function (func)
void cpm(uint16_t user_func, uint8_t order, uint16_t start, uint16_t length, uint8_t mtu, struct canfd_frame *cf)
{
//	uint64_t rc;
//	uint64_t max=(1<<len);

	// choose userfunction
	functions[user_func](order, start, length, mtu, cf);

}
