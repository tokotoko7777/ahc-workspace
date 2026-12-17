#include "recourse_observer.hpp"
#include <cassert>
#include <iostream>
#include <sstream>
#include <utility>

int main() {
    ahc045_probe::Seam snap;
    snap.n=6;
    ahc045_probe::store(std::move(snap));
    assert(!ahc045_probe::failed());
    auto a=ahc045_probe::take();
    assert(a&&a->n==6);
    assert(!ahc045_probe::take());
    ahc045_probe::Seam one,two;
    ahc045_probe::store(std::move(one));
    // Artificial duplicate capture is an interruption. Drop its pending analysis, not solver state.
    ahc045_probe::store(std::move(two));
    assert(ahc045_probe::failed());
    assert(!ahc045_probe::take());
    std::ostringstream log;
    ahc045_probe::emit_error(log,"capture_failed");
    assert(log.str()=="AHC045OBS {\"version\":1,\"status\":\"capture_failed\"}\n");
    std::cout<<"duplicate capture is fail-closed and diagnostics-only\n";
}
