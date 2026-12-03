#include "swd_request.h"
#include <assert.h>

int main(void)
{
    assert(swd_request_byte(0) == 0x81);
    assert(swd_request_byte(2) == 0xa5);
    assert(swd_request_byte(15) == 0x9f);
    assert(swd_request_byte(0xf2) == 0xa5);
}
