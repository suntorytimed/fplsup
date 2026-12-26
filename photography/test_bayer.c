#include "../hdr/score_filename.h"
#include "../hdr/fused_bayer.h"
#include "photo.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

/* Exercise the same black subtraction and sampling as the HDR preview.
   Identity geometry only. Four sensor lines per output row. */
extern uint32_t fpl_still_score(void *);
int main(void) {
    assert(score_filename("DCIM/100SIGMA/_SDI0897.JPG")==0x80000381u);
    assert(score_filename("SDIM0001.JPG")==1);
    assert(score_filename("_SDI12A4.JPG")==UINT32_MAX);
    assert(score_filename("bad")==UINT32_MAX);
    static uint16_t full[1584][2384];
    assert(fpl_still_score(full)==65535);
    double patch[32*32];
    for(int y=0;y<32;y++) for(int x=0;x<32;x++) {
        patch[y*32+x]=full[776+y][1176+x]=1000+100*(x%2)+30*(y%2);
    }
    ManualFocus mf={0};
    double ref=focus_score(&mf,patch,32,32,0);
    assert(fpl_still_score(full)==(unsigned)lround(ref*4096));
    assert(full[776][1176]==1000);
    enum { W=96,H=1024, X=W/4,Y=H/4 };
    static uint8_t raw[2*W*H];
    uint16_t grid[X*Y];
    uint32_t table[13]={0x1fff0800};
    for(int i=1;i<13;i++) table[i]=0x80008000;
    const double rates[]={100,120,600};
    double strips[3][Y];
    const double *regions[]={strips[0],strips[1],strips[2]};
    for(unsigned fmt=0;fmt<3;fmt++) for(int f=0;f<3;f++) {
        unsigned bits=12+fmt*2;
        const double dt=.00004;
        for(unsigned i=0;i<W*H;i++) {
            double phase=2*acos(-1)*rates[f]*dt*(i/W);
            unsigned value=(fmt?512:128)+lround((700+300*((i%W)/32))*(1+.15*cos(phase)));
            if(bits==16) {
                raw[i*2]=value;
                raw[i*2+1]=value>>8;
            } else for(unsigned j=0;j<bits;j++) {
                unsigned bit=i*bits+j;
                if(bit%8==0) raw[bit/8]=0;
                raw[bit/8]|=((value>>(bits-1-j))&1)<<(7-bit%8);
            }
        }
        struct fused_args job={raw,grid,table,fmt,X,Y,W,H,W,H,0,0};
        assert(hdr_fused(&job));
        for(int r=0;r<3;r++) for(int y=0;y<Y;y++) {
            double sum=0;
            for(int x=0;x<8;x++) sum+=grid[y*X+r*8+x];
            strips[r][y]=sum/8;
        }
        FrameBand band=analyze_frame(regions,Y,4*dt,rates,3);
        assert(band.hz==rates[f]);
        for(int y=0;y<Y;y++) {
            double v=correct_row(band.model,strips[1][y],2*acos(-1)*band.hz*4*dt*y,65535);
            assert(fabs(v/band.model.mean-1000)<2);
        }
    }
    puts("PASS: HDR Bayer pipeline, three formats x three light frequencies");
}
