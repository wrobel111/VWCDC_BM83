#include "PowerHold/AccTimer.h"
#include <cassert>
#include <cstdio>
using State = AccTimer::State;
int main() {
    AccTimer a;
    assert(a.update(0,2100)==State::Run);
    assert(a.update(10,0)==State::Run);
    assert(a.update(80,2100)==State::Run);
    assert(a.update(10010,2100)==State::Run);
    assert(a.update(10100,1200)==State::Run);
    assert(a.update(10179,0)==State::Run);
    assert(a.update(10180,0)==State::Shutdown);
    assert(a.update(20099,1400)==State::Shutdown);
    assert(a.update(20100,1500)==State::Run);
    assert(a.update(30100,1400)==State::Run);
    assert(a.update(30200,0)==State::Run);
    assert(a.update(40199,0)==State::Shutdown);
    assert(a.update(40200,0)==State::Release);
    assert(a.update(40210,0)==State::Release);
    assert(a.update(40220,1600)==State::Run);
    const uint32_t start=0xffffff00u;
    assert(a.update(start,0)==State::Run);
    assert(a.update(start+9999u,0)==State::Shutdown);
    assert(a.update(start+10000u,0)==State::Release);
    puts("AccTimer OK");
}
