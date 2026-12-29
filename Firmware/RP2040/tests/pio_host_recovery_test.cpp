#include "USBHost/PioHostRecoveryPolicy.h"
#include <cassert>
#include <cstdint>
int main() {
    PioHostRecoveryPolicy p;
    assert(!p.due(10000));
    p.attach(100);
    assert(!p.due(2599));
    assert(p.begin_retry(2600));
    assert(p.retries == 1);
    p.attach(2700);
    assert(p.begin_retry(5200));
    assert(p.retries == 2);
    p.remove();
    assert(!p.due(10000));
    p.attach(10100);
    assert(!p.begin_retry(12600));
    assert(p.exhausted && !p.due(30000));
    p.attach(31000);
    assert(!p.begin_retry(35000));
    p.configured();
    assert(p.retries == 0 && !p.exhausted);
    p.attach(UINT32_MAX - 100);
    assert(!p.due(100));
    assert(p.begin_retry(2400));

    PioHostTransferRecoveryPolicy q;
    assert(!q.due(100000)); // idle is not an error
    for (uint32_t n = 0; n < 8; ++n) q.observe(1, 0, n * 10, true);
    assert(!q.due(70)); // short burst
    q.observe(1, 0, 1000, false);
    assert(!q.due(1000));
    for (uint32_t n = 0; n < 8; ++n) q.observe(1, 0, 2000 + n * 200, true);
    assert(q.due(3400));
    q.unmount(2, 0); // different interface must not cancel
    assert(q.due(3400));
    q.unmount(1, 0);
    assert(!q.due(3400));
    for (uint32_t n = 0; n < 8; ++n) q.observe(1, 0, 4000 + n * 200, true);
    assert(q.begin_retry(5400));
    assert(q.retries == 1 && !q.due(5400));
    q.observe(1, 0, 5500, true);
    q.observe(1, 0, 7101, true); // gap resets streak
    assert(q.failures == 1);
    for (uint32_t n = 0; n < 8; ++n) q.observe(2, 0, 8000 + n * 200, true);
    assert(q.begin_retry(9400));
    assert(q.retries == 2);
    for (uint32_t n = 0; n < 8; ++n) q.observe(2, 0, 10000 + n * 200, true);
    assert(!q.begin_retry(11400));
    assert(q.exhausted && !q.due(11400));
    assert(!q.begin_retry(11401));
    PioHostTransferRecoveryPolicy r;
    for (uint32_t n = 0; n < 8; ++n) r.observe(1, 0, UINT32_MAX - 700 + n * 200, true);
    assert(r.begin_retry(699)); // timestamp wrap
}
