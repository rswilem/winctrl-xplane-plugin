#include "felis-fuel-progress.h"
#include <cassert>
#include <iostream>
using namespace FelisFuel;
int main() {
    Lines l={
        "        PROGRESS     1/2",
        " LAST  DIST  ETE FUEL-LB",
        "UGSEV   0.4             ",
        " TO                     ",
        "REDAD  32.7  0:04       ",
        " NEXT                   ",
        "DEUCA  58.9  0:07       ",
        " DEST                   ",
        "SBGR    281  0:43       ",
        " TOP OF DES             ",
        "T/D     149  0:19       ",
        " NAVIGATION             ",
        "          GNSS1         ",
        "[                      ]"
    };
    const double fuel=25059.408, flow=0.683909+0.6867878+0.68486667+0.6910785;
    assert(fuelColumn(l)==17);
    auto e=makeEdits(l,fuel,flow);
    assert(e.size()==5);
    assert(e[0].row==1 && e[0].col==17 && e[0].text=="FUEL-KG" && e[0].small);
    assert(e[1].row==4 && e[1].col==19 && e[1].text=="24400");
    assert(e[2].row==6 && e[2].col==19 && e[2].text=="23906");
    assert(e[3].row==8 && e[3].col==19 && e[3].text=="17973");
    assert(e[4].row==10 && e[4].col==19 && e[4].text=="21928");
    auto displayed=l;
    for(auto& row: displayed) row=cells(row);
    for(auto& edit:e) displayed[edit.row].replace(edit.col,edit.text.size(),edit.text);
    for(int i=0;i<14;++i) {
        assert(displayed[i].substr(0,17)==cells(l[i]).substr(0,17));
        if(i!=1 && i!=4 && i!=6 && i!=8 && i!=10) assert(displayed[i]==cells(l[i]));
        std::cout << displayed[i] << '\n';
    }
    auto last=makeEdits(l,fuel,flow,25110.0);
    assert(last.back().row==2 && last.back().text=="25110");
    auto changed=l; changed[0]="        PROGRESS     2/2"; assert(makeEdits(changed,fuel,flow).empty());
    changed=l; changed[8]=cells(changed[8]); changed[8].replace(19,5,"15000"); assert(makeEdits(changed,fuel,flow).empty());
    changed=l; changed[10]="T/D     ---  -:--"; assert(makeEdits(changed,fuel,flow).size()==4);
    assert(makeEdits(l,fuel,0).empty());
    std::cout << "Live-capture regression tests passed.\n";
}
