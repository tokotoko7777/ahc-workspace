#pragma once
#include <chrono>
#include <cstdint>
#include <ratio>
namespace ahc045_probe_test {
// Counter clock, not physical time. Never included by the operational overlay.
struct Clock {
    using rep=std::int64_t;
    using period=std::micro;
    using duration=std::chrono::duration<rep,period>;
    using time_point=std::chrono::time_point<Clock,duration>;
    static constexpr bool is_steady=true;
    static time_point now() noexcept {
        static rep k=0;
        return time_point(duration(++k*17));
    }
};
}
