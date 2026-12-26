#include "photo.h"
#include <math.h>

static const double pi = 3.141592653589793;

/* Least squares including a DC term for non-integral cycle counts. */
Band fit_band(const double *rows, int n, double dt, double hz) {
    Band none = {0};
    double step = 2*pi*dt*hz;
    if (!rows || n < 16 || !(step*n >= 4*pi && step < pi)) return none;
    double x=0,y=0,z=0,xx=0,xy=0,yy=0,xz=0,yz=0,zz=0;
    for (int i=0;i<n;i++) {
        double a=cos(step*i), b=sin(step*i), v=rows[i];
        if (!isfinite(v) || v<0) return none;
        x+=a; y+=b; z+=v;
        xx+=a*a; xy+=a*b; yy+=b*b; xz+=a*v; yz+=b*v; zz+=v*v;
    }
    xx-=x*x/n; xy-=x*y/n; yy-=y*y/n;
    xz-=x*z/n; yz-=y*z/n; zz-=z*z/n;
    double det=xx*yy-xy*xy;
    if (!(det>1e-8 && zz>1e-10*z*z/n)) return none;
    double a=(xz*yy-yz*xy)/det, b=(yz*xx-xz*xy)/det;
    double mean=(z-a*x-b*y)/n;
    if (!(mean>0 && hypot(a,b)<mean)) return none;
    return (Band){mean,a,b,fmin(1,(a*xz+b*yz)/zz)};
}

double correct_row(Band b, double v, double phase, double saturation) {
    if (!(b.confidence>=.85 && b.mean>0 && v>0 && v<saturation)) return v;
    double gain=1+(b.cosine*cos(phase)+b.sine*sin(phase))/b.mean;
    if (!(gain>=.75 && gain<=1.25)) return v;
    return fmin(saturation,v/gain);
}

/* Relative modulation remaining after integrating sinusoidal illumination. */
static double residual(double hz,double t) {
    double x=pi*hz*t;
    return fabs(sin(x)/x);
}
Exposure choose_time(Exposure m,double longest,double low,double high,
                     double hz,const double *times,int n) {
    Exposure best={0,0,1};
    if (!(hz>0 && isfinite(hz) && m.seconds>0 && m.iso>0 && times)) return best;
    double cost=INFINITY;
    for (int i=0;i<n;i++) {
        double t=times[i];
        if (!(t>0 && t<=longest)) continue;
        double iso=m.iso*m.seconds/t;
        if (!(iso>=low && iso<=high)) continue;
        double r=residual(hz,t), score=r+.02*fabs(log2(t/m.seconds));
        if (score<cost) {
            best=(Exposure){t,iso,r};
            cost=score;
        }
    }
    return best;
}

double detect_hz(const double *rows,int n,double dt,const double *candidates,int count) {
    double winner=0, best=0, second=0;
    for(int i=0;i<count;i++) {
        Band b=fit_band(rows,n,dt,candidates[i]);
        if (hypot(b.cosine,b.sine)<.01*b.mean) continue;
        if (b.confidence>best) {
            second=best;
            best=b.confidence;
            winner=candidates[i];
        } else second=fmax(second,b.confidence);
    }
    return best>=.85 && best-second>.1 ? winner : 0;
}

FrameBand analyze_frame(const double *regions[3], int n, double dt,
                        const double *frequencies, int count) {
    FrameBand none={0}, result={0,{1,0,0,1}};
    if (!regions || !frequencies || count<=0) return none;
    double x[3],y[3];
    for (int i=0;i<3;i++) {
        double hz=detect_hz(regions[i],n,dt,frequencies,count);
        if (!hz || (i && hz!=result.hz)) return none;
        result.hz=hz;
        Band b=fit_band(regions[i],n,dt,hz);
        x[i]=b.cosine/b.mean;
        y[i]=b.sine/b.mean;
        if (hypot(x[i],y[i])>.25) return none;
        for (int j=0;j<i;j++)
            if (hypot(x[i]-x[j],y[i]-y[j])>.025) return none;
        result.model.cosine+=x[i]/3;
        result.model.sine+=y[i]/3;
        result.model.confidence=fmin(result.model.confidence,b.confidence);
    }
    return result;
}

Exposure plan_aperture(FlickerLock *lock,FrameBand frame,Exposure m,
                       double longest,double low,double high,const double *times,int n) {
    if (!(frame.hz>0 && isfinite(frame.hz) && frame.model.confidence>=.85)) {
        *lock=(FlickerLock){0};
        return m;
    }
    if (frame.hz!=lock->hz) *lock=(FlickerLock){.hz=frame.hz};
    if (lock->frames<3) lock->frames++;
    if (lock->frames<3) return m;
    Exposure best=choose_time(m,longest,low,high,lock->hz,times,n);
    if (!best.seconds) return m;
    /* Avoid exposure churn when a fast shutter cannot average the cycle. */
    if (m.seconds>0 && m.seconds<=longest && m.iso>=low && m.iso<=high) {
        m.residual=residual(lock->hz,m.seconds);
        if (m.residual-best.residual<.05) return m;
    }
    return best;
}
