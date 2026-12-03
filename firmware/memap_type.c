#include "memap.h"

bool memap_system_type(uint32_t idr)
{
    const uint32_t arm_memory_ap = (0x23bu << 17) | (8u << 13);
    if ((idr & 0x0fffe000) != arm_memory_ap)
        return false;
    switch (idr & 15) {
    case 1: // AHB3
    case 4: // AXI3/4
    case 5: // AHB5
    case 7: // AXI5
    case 8: // AHB5 with HPROT
        return true;
    default:
        return false;
    }
}
