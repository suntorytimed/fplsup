#ifndef FPL_PHOTO_H
#define FPL_PHOTO_H
/* Host prototype. All time values are seconds, frequencies are optical Hz.
   Input rows are linear black-subtracted same-channel averages. */
typedef struct { double mean, cosine, sine, confidence; } Band;
Band fit_band(const double *rows, int count, double row_time, double hz);
double correct_row(Band band, double signal, double phase, double saturation);
typedef struct { double seconds, iso, residual; } Exposure;
Exposure choose_time(Exposure metered, double longest, double min_iso,
                     double max_iso, double hz, const double *times, int count);
typedef struct {
    unsigned lost, stable, evidence_ms, samples;
    int direction, pending;
} Focus;
typedef struct { double peak; } ManualFocus;
/* Same-subject linear luminance patch, noise standard deviation in pixel units. */
double focus_score(ManualFocus *state, const double *pixels, int width, int height,
                   double noise);
typedef enum { TRACK, HOLD, REACQUIRE } Action;
/* Signed focus error in units of acceptable defocus. */
Action focus_step(Focus *state, double error, double confidence, unsigned elapsed_ms);
/* Returns zero if no single candidate explains the row pattern. */
double detect_hz(const double *rows,int n,double dt,const double *candidates,int count);
/* Three horizontal regions, each containing n row averages.
   Output is a normalized model. A zero frequency disables correction. */
typedef struct { double hz; Band model; } FrameBand;
FrameBand analyze_frame(const double *regions[3], int n, double dt,
                        const double *frequencies, int count);
typedef struct { double hz; unsigned frames; } FlickerLock;
/* Three successive agreeing frames required before changing exposure. */
Exposure plan_aperture(FlickerLock *lock,FrameBand frame,Exposure metered,
                       double longest,double low,double high,const double *times,int n);
#endif
