#ifndef RIG_SUPPORT_H
#define RIG_SUPPORT_H

#include "rigbase.h"

// Current transceiver state.
extern XCVR_STATE *vfo;

// Application progress reporting.
extern void update_progress(int);

// Serial communications.
extern Cserial *RigSerial;

// Transceiver control labels.
extern void break_in_label(const char *);
extern void noise_blanker_label(const char *, int on = 0);
extern void noise_reduction_label(const char *, int on = 0);
extern void auto_notch_label(const char *, int on = 0);

extern void highlight_vfo(void *);
extern void updateBandwidthControl(void *);

#endif // RIG_SUPPORT_H
