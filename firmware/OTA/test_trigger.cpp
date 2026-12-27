#include "OtaTrigger.h"
#include <cassert>
#include <cstdio>
using R = OtaTrigger::Request;
static R radio(OtaTrigger& a, uint32_t t, uint32_t duration) {
    for (unsigned i=0; i<4; ++i)
        assert(a.selectDisc(t + i*500, (i%2) ? 1 : 6) == R::None);
    return a.selectDisc(t + duration, 6);
}
int main() {
    OtaTrigger a;
    assert(radio(a, 100, 5000) == R::Radio);
    assert(radio(a, 10000, 5001) == R::None);
    a.cancelRadio();
    assert(radio(a, UINT32_MAX-900, 2000) == R::Radio);
    assert(a.selectDisc(3000,6)==R::None);
    assert(a.selectDisc(3100,1)==R::None);
    assert(a.selectDisc(3200,2)==R::None);
    assert(a.selectDisc(3300,6)==R::None);
    assert(a.selectDisc(3400,1)==R::None);
    assert(a.selectDisc(3500,6)==R::None);
    a.cancelRadio();
    assert(a.selectDisc(3600,1)==R::None);
    assert(a.selectDisc(3700,6)==R::None);
    assert(radio(a, 3900, 2500)==R::Radio);
    OtaTrigger b;
    for (uint32_t t=0;t<=6000;t+=10) assert(b.pollButton(t,true)==R::None);
    assert(b.pollButton(6010,false)==R::None);
    assert(b.pollButton(6040,false)==R::None);
    assert(b.pollButton(6100,true)==R::None);
    assert(b.pollButton(6110,false)==R::None);
    assert(b.pollButton(6120,true)==R::None);
    assert(b.pollButton(6150,true)==R::None);
    assert(b.pollButton(11119,true)==R::None);
    assert(b.pollButton(11120,true)==R::Button);
    assert(b.pollButton(20000,true)==R::None);
    assert(b.pollButton(20010,false)==R::None);
    assert(b.pollButton(20040,false)==R::None);
    assert(b.pollButton(UINT32_MAX-99,true)==R::None);
    assert(b.pollButton(UINT32_MAX-60,true)==R::None);
    assert(b.pollButton(4900,true)==R::Button);
    std::puts("OTA triggers OK");
}
