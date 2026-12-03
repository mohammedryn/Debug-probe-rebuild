#include "memap.h"
#include <assert.h>
int main(void)
{
    assert(memap_system_type(0x24770011));
    assert(memap_system_type(0x44770004));
    assert(!memap_system_type(0x24770002));
    assert(!memap_system_type(0x14760007));
    assert(!memap_system_type(0));
}
