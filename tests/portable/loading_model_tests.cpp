#include "LedoGDILoadingModel.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){LoadingStyle s;assert(loading_interval(s)==34);assert(loading_phase(0,s)==0);assert(loading_phase(450,s)==500);assert(loading_phase(900,s)==0);s.clockwise=false;assert(loading_phase(225,s)==750);s.fps=0;assert(loading_interval(s)==1000);s.fps=999;assert(loading_interval(s)==17);s.period_ms=0;assert(loading_phase(50,s)==500);}
