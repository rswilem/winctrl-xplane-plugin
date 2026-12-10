#include "felis-fuel-progress.h"
#include <cassert>
#include <iostream>
using namespace FelisFuel;
int main() {
    Lines l={"       PROGRESS      1/2", " LAST  DIST  ETE FUEL-LB", "OBDUV  17.7", " TO", "OPTEB  95.8 0:11", " NEXT", "EVTOR   114 0:14", " DEST", "SBGR    475 1:08", " TOP OF DES", "T/D     343 0:44", " NAVIGATION", "        GNSS1", "[                      ]"};
    assert(fuelColumn(l)==17);
    auto e=makeEdits(l,24000,3.0);
    assert(e.size()==5 && e[0].text=="FUEL-KG");
    assert(e[1].row==4 && e[1].text=="22020");
    assert(e[2].row==6 && e[2].text=="21480");
    assert(e[3].row==8 && e[3].text=="11760");
    assert(e[4].row==10 && e[4].text=="16080");
    assert(makeEdits(l,24000,3.0,24500).back().text=="24500");
    for (auto edit:e) { assert(edit.col>=17 && edit.col+edit.text.size()<=24); }
    auto original=l; l[0]="PROGRESS 2/2"; assert(makeEdits(l,24000,3).empty());
    l=original; l[8]="SBGR    475 1:08  15000"; assert(makeEdits(l,24000,3).empty());
    l=original; l[3]="OTHER"; assert(makeEdits(l,24000,3).empty());
    l=original; l[4]="OPTEB  95.8 --:--"; assert(makeEdits(l,24000,3).size()==4);
    assert(makeEdits(l,24000,0).empty());
    assert(makeEdits(l,1000,3)[2].text[0]=='-');
    assert(minutes("  12:59 ")==779); assert(!minutes("  1:60 ")); assert(!minutes("  1:2 "));
    std::cout << "All synthetic PROGRESS page tests passed.\n";
}
