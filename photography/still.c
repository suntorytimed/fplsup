#include <stdint.h>
/* Invoked inside the HDR VFP guard, only on the 2384 x 1584 linear grid.
   Return center gradient RMS / mean in Q12. Reserve 0xffff for dark input. */
uint32_t fpl_still_score(void *grid)
{
    const uint16_t *p=grid;
    if (!p) return 65535;
    double sum=0, energy=0;
    for (unsigned y=0;y<32;y++) {
        const uint16_t *row=p+(776+y)*2384+1176;
        for (unsigned x=0;x<32;x++) {
            double v=row[x];
            sum+=v;
            if (x) { double d=v-row[x-1]; energy+=d*d; }
            if (y) { double d=v-(row-2384)[x]; energy+=d*d; }
        }
    }
    if (sum<=0) return 65535;
    double q=__builtin_sqrt(energy/1984.)*(4096.*1024.)/sum;
    return q>=65534 ? 65534 : (uint32_t)(q+.5);
}
