#include "LedoGDINumericModel.hpp"
#include <cassert>
#include <climits>
using namespace ledo_gdi;
int main(){int v=99;assert(parse_fixed(L"-2,5",2,v)&&v==-250);assert(parse_fixed(L".05",2,v)&&v==5);assert(parse_fixed(L"+1",6,v)&&v==1000000);assert(parse_fixed(L"-2147483648",0,v)&&v==INT_MIN);assert(parse_fixed(L"2147.483647",6,v)&&v==INT_MAX);
 for(auto s:{L"",L"-",L".",L"1.",L"1,2.3",L"1.234",L"9999999999999999",L" 2",L"2e1"}){v=9;assert(!parse_fixed(s,2,v)&&v==9);}
 assert(!parse_fixed(L"2147483648",0,v));assert(!parse_fixed(L"-2147.483649",6,v));assert(!parse_fixed(L"1",7,v));
 for(unsigned d=0;d<=6;++d)for(int n:{INT_MIN,INT_MAX,-100001,-1,0,1,100001}){wchar_t s[32]{};assert(format_fixed(n,d,s));assert(parse_fixed(s,d,v)&&v==n);}
 wchar_t s[32]{};assert(!format_fixed(0,7,s));
}
