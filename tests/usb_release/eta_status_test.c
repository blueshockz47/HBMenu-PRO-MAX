#include <assert.h>
#include "status.h"
#define MIB (UINT64_C(1)<<20)
int main(void) {
    app_status_t s = {.state=ST_TRANSFER,.start_ms=1000,.last_write_ms=1000,
                      .sample_ms=1000,.total=8ULL<<30};
    status_rate_sample(&s, 100*MIB, 2000);
    assert(status_eta_seconds(&s, 2000) == UINT64_MAX);
    status_rate_sample(&s, 180*MIB, 3000);
    assert(status_xfer_rate(&s,3000)>80*MIB && status_xfer_rate(&s,3000)<100*MIB);
    assert(status_eta_seconds(&s,3000)>0 && status_eta_seconds(&s,3000)<120);
    assert(status_eta_seconds(&s,6500) == UINT64_MAX);
    s.done=s.total;
    assert(status_eta_seconds(&s,3100) == UINT64_MAX);
    s.state=ST_FINALIZING;
    assert(status_eta_seconds(&s,3100) == UINT64_MAX);
    s.state=ST_COMPLETE;s.finish_ms=5000;
    assert(status_eta_seconds(&s,5000) == 0);

    status_init();
    status_xfer_begin(DIR_TO_SWITCH,"fixture",UINT64_MAX);
    status_xfer_received(8ULL<<30);
    status_xfer_progress(7ULL<<30);
    status_xfer_set_total(8ULL<<30);
    status_xfer_finalizing();
    status_snapshot(&s);
    assert(s.state==ST_FINALIZING && s.received==(8ULL<<30) && s.done==(7ULL<<30));
    assert(s.files_to_switch==0);
    status_xfer_progress(8ULL<<30);
    status_xfer_end(true);
    status_snapshot(&s);
    assert(s.state==ST_COMPLETE && s.done==s.total && s.bytes_to_switch==(8ULL<<30));
    assert(s.files_to_switch==1);
    status_xfer_begin(DIR_TO_SWITCH,"failure",1024);
    status_xfer_received(1024);
    status_xfer_finalizing();
    status_xfer_end(false);
    status_snapshot(&s);
    assert(s.state==ST_SESSION && s.files_to_switch==1);
}
