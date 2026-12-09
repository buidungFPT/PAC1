#include "../Source/PACI1/JaegerAttack.h"
#include <cassert>
#include <iostream>
int main()
{
    using namespace JaegerAttack;
    for (int model : {0,5}) assert(IsRanged(model));
    for (int model : {-1,1,2,3,4,6,7}) assert(!IsRanged(model));
    Cycle attack;
    assert(!attack.Advance(.1, true));
    assert(attack.Active && attack.Extension() == 0);
    assert(!attack.Advance(.2, false));
    assert(attack.Advance(.15, false));
    assert(attack.Extension() > .9);
    assert(!attack.Advance(.01, false));
    assert(!attack.Advance(1., false));
    assert(!attack.Active && attack.Extension() == 0);
    const int side = attack.Side;
    attack.Advance(.01, true);
    assert(attack.Active && attack.Side != side);
    int impacts = 0;
    for(int i=0; i<500; ++i) impacts += attack.Advance(.01, true);
    assert(impacts >= 4 && impacts <= 6);
    std::cout << "Jaeger attack tests passed\n";
}
