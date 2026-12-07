#include "../gfm_libm.h"

double gfm_i_math_oflow(uint32_t sign)
{
	return gfm_i_math_xflow(sign, 0x1p769);
}
