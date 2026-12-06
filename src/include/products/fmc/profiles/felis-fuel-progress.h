// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include <algorithm>

namespace FelisFuel {
using Lines = std::array<std::string, 14>;
struct Edit { int row; int col; std::string text; bool small; };
inline std::string trim(std::string s) {
    std::replace(s.begin(), s.end(), '\0', ' ');
    auto a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
    return a == std::string::npos ? std::string{} : s.substr(a, b-a+1);
}
inline std::string cells(std::string s) {
    std::replace(s.begin(), s.end(), '\0', ' ');
    s.resize(24, ' '); return s;
}
inline std::optional<int> minutes(const std::string& s) {
    auto colon = s.find(':');
    if (colon == std::string::npos || colon == 0 || colon+2 >= s.size()) return {};
    auto digit=[](char c){ return c>='0' && c<='9'; };
    if (!digit(s[colon+1]) || !digit(s[colon+2]) || (colon+3<s.size() && digit(s[colon+3]))) return {};
    size_t start=colon;
    while (start && digit(s[start-1])) --start;
    if (start==colon || colon-start>3) return {};
    int h=0; for(auto i=start;i<colon;++i) h=h*10+s[i]-'0';
    int m=(s[colon+1]-'0')*10+s[colon+2]-'0';
    if (m>=60 || h>99) return {};
    return h*60+m;
}
inline std::optional<int> fuelColumn(const Lines& l) {
    if (l[0].find("PROGRESS")==std::string::npos || l[0].find("1/2")==std::string::npos) return {};
    auto hdr=cells(l[1]); auto col=hdr.find("FUEL-LB");
    if (col==std::string::npos || col<15 || col+7>24 || hdr.find("LAST")==std::string::npos || hdr.find("DIST")==std::string::npos || hdr.find("ETE")==std::string::npos) return {};
    if (trim(l[3])!="TO" || trim(l[5])!="NEXT" || trim(l[7])!="DEST" || trim(l[9])!="TOP OF DES" || trim(l[11])!="NAVIGATION") return {};
    // Never mix our estimates with native fuel data, or overwrite other content.
    for(int row : {2,4,6,8,10}) if(!trim(cells(l[row]).substr(col)).empty()) return {};
    return static_cast<int>(col);
}
inline std::string waypoint(const std::string& s) {
    auto p=trim(s); return p.substr(0,p.find(' '));
}
inline std::vector<Edit> makeEdits(const Lines& l, double fuelKg, double flowKgSec, std::optional<double> lastFuel = {}) {
    auto col=fuelColumn(l);
    if(!col || !std::isfinite(fuelKg) || fuelKg<0 || fuelKg>250000 || !std::isfinite(flowKgSec) || flowKgSec<=0 || flowKgSec>30) return {};
    std::vector<Edit> edits;
    auto add=[&](int row,double kg){
        if(!std::isfinite(kg)) return;
        auto text=std::to_string(std::llround(kg));
        if(text.size()>static_cast<size_t>(24-*col)) return;
        int pos=24-static_cast<int>(text.size()); edits.push_back({row,pos,text,false});
    };
    for(int row : {4,6,8,10}) {
        if(waypoint(l[row]).empty()) continue;
        auto m=minutes(cells(l[row]).substr(0,*col));
        if(m) add(row,fuelKg-flowKgSec*60*(*m));
    }
    if(edits.empty()) return {};
    if(lastFuel && !waypoint(l[2]).empty()) add(2,*lastFuel);
    edits.insert(edits.begin(),{1,*col,"FUEL-KG",true});
    return edits;
}
} // namespace FelisFuel
