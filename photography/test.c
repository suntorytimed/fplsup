#include "photo.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void) {
    double rows[1024],step=2*acos(-1)*.00005*100;
    for(int i=0;i<1024;i++) rows[i]=500+70*cos(i*step+.7);
    double hz[]={100,120,600,101};
    assert(detect_hz(rows,1024,.00005,hz,3)==100);
    assert(!detect_hz(rows,1024,.00005,hz,4));
    double left[1024],right[1024];
    const double *regions[]={left,rows,right};
    for(int i=0;i<1024;i++) {
        left[i]=rows[i]*.3+sin(i);
        right[i]=rows[i]*1.5+cos(i);
    }
    FrameBand frame=analyze_frame(regions,1024,.00005,hz,3);
    assert(frame.hz==100);
    for(int i=0;i<1024;i++)
        assert(fabs(correct_row(frame.model,rows[i],i*step,1023)-500)<.1);
    for(int i=0;i<1024;i++) right[i]=1000-rows[i];
    assert(!analyze_frame(regions,1024,.00005,hz,3).hz);
    for(int i=0;i<1024;i++) right[i]=500;
    assert(!analyze_frame(regions,1024,.00005,hz,3).hz);
    Band b=fit_band(rows,1024,.00005,100);
    assert(b.confidence>.999);
    for(int i=0;i<1024;i++)
        assert(fabs(correct_row(b,rows[i],i*step,1023)-500)<1e-6);
    assert(correct_row(b,1023,0,1023)==1023);
    assert(fit_band(rows,1024,.00005,120).confidence<.85);
    for(int i=0;i<1024;i++) rows[i]=500;
    assert(!fit_band(rows,1024,.00005,100).confidence);
    double t[]={.01,.002,1./600,.001};
    Exposure m={.002,800,0};
    Exposure e=choose_time(m,.002,100,3200,600,t,4);
    assert(e.seconds==t[2] && fabs(e.iso-960)<1e-6 && e.residual<1e-6);
    e=choose_time(m,.002,100,3200,100,t,4);
    assert(e.seconds==.002 && e.residual>.9);
    assert(!choose_time(m,.001,100,800,100,t,4).seconds);
    FlickerLock lock={0};
    FrameBand strong={600,{.confidence=.99}};
    for(int i=0;i<2;i++)
        assert(plan_aperture(&lock,strong,m,.002,100,3200,t,4).seconds==m.seconds);
    assert(plan_aperture(&lock,strong,m,.002,100,3200,t,4).seconds==t[2]);
    assert(plan_aperture(&lock,(FrameBand){0},m,.002,100,3200,t,4).seconds==m.seconds);
    assert(!lock.frames);
    strong.hz=100;
    for(int i=0;i<4;i++)
        assert(plan_aperture(&lock,strong,m,.002,100,3200,t,4).seconds==m.seconds);
    Focus s={0};
    assert(focus_step(&s,2,.9,33)==TRACK);
    assert(focus_step(&s,.6,.9,33)==HOLD);
    assert(focus_step(&s,1.1,.9,33)==HOLD);
    assert(focus_step(&s,1.5,.9,33)==TRACK);
    assert(focus_step(&s,3,.1,100)==HOLD);
    assert(focus_step(&s,3,.1,80)==REACQUIRE);
    for(int i=0;i<30;i++) assert(focus_step(&s,3,.1,33)==HOLD);
    assert(focus_step(&s,3,.95,20)==TRACK);
    assert(focus_step(&s,3,.1,200)==REACQUIRE);
    puts("PASS: row correction, exposure selection, focus transitions");
}
