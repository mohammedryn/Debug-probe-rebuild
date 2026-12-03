#include "wire_command.h"
#include <assert.h>
int main(void)
{
    assert(wire_command(1, false, 0) == 0);
    assert(wire_command(32, true, 31) == 2047);
    assert(wire_command(8, true, 5) == (5 << 6 | 1 << 5 | 7));
}
