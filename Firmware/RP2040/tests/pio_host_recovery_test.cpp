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
}
