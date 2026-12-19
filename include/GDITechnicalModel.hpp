#pragma once
#include "GDIVisualModels.hpp"
namespace gdi_engine {
inline constexpr double technical_pi=3.14159265358979323846;
// Clockwise sweep from lower-left through twelve o'clock to lower-right.
inline int rotary_value_at(double dx,double dy,int previous=50) noexcept {
 if(!std::isfinite(dx)||!std::isfinite(dy)||(dx==0&&dy==0))return std::clamp(previous,0,100);
 double a=std::atan2(dy,dx)-technical_pi*.75;if(a<0)a+=2*technical_pi;if(a<0)a+=2*technical_pi;
 const double span=technical_pi*1.5;if(a>span)return a-span<2*technical_pi-a?100:0;
 return std::clamp(int(std::lround(a/span*100)),0,100);
}
struct TechnicalPoint {double x=0,y=0;};
enum class TechnicalScale {Linear,Logarithmic};
struct TechnicalAxis {double minimum=0,maximum=100;TechnicalScale scale=TechnicalScale::Linear;
 bool valid()const noexcept{return std::isfinite(minimum)&&std::isfinite(maximum)&&maximum>minimum&&(scale==TechnicalScale::Linear||minimum>0);}
 bool normalize(double v,double& result)const noexcept {if(!valid()||!std::isfinite(v)||v<minimum||v>maximum)return false;result=scale==TechnicalScale::Linear?unit_ratio(v,minimum,maximum):unit_ratio(std::log(v),std::log(minimum),std::log(maximum));return true;}
};
inline bool scatter_position(TechnicalPoint p,const TechnicalAxis& x,const TechnicalAxis& y,Box b,TechnicalPoint& result) noexcept {double u,v;if(b.width<=0||b.height<=0||!x.normalize(p.x,u)||!y.normalize(p.y,v))return false;result={b.x+u*(b.width-1),b.y+(1-v)*(b.height-1)};return true;}
inline bool polar_position(double angle,double magnitude,const TechnicalAxis& radial,Box b,TechnicalPoint& result) noexcept {double r;if(!std::isfinite(angle)||b.width<=0||b.height<=0||!radial.normalize(magnitude,r))return false;double radius=(std::min(b.width,b.height)-1)*.5*r;result={b.x+(b.width-1)*.5+std::cos(angle)*radius,b.y+(b.height-1)*.5+std::sin(angle)*radius};return true;}
}
namespace gdi_engine {
struct CalendarDate {int year=2026,month=1,day=1;};
struct ClockTime {int hour=0,minute=0;};
constexpr bool leap_year(int year) noexcept{return year%4==0&&(year%100!=0||year%400==0);}
constexpr int days_in_month(int year,int month) noexcept {constexpr int days[]={31,28,31,30,31,30,31,31,30,31,30,31};return month>=1&&month<=12?days[month-1]+(month==2&&leap_year(year)?1:0):0;}
constexpr bool valid_date(CalendarDate d) noexcept{return d.year>=1900&&d.year<=2100&&d.day>=1&&d.day<=days_in_month(d.year,d.month);}
constexpr bool valid_time(ClockTime t) noexcept{return t.hour>=0&&t.hour<24&&t.minute>=0&&t.minute<60;}
constexpr CalendarDate clamp_date(CalendarDate d) noexcept {d.year=std::clamp(d.year,1900,2100);d.month=std::clamp(d.month,1,12);d.day=std::clamp(d.day,1,days_in_month(d.year,d.month));return d;}
}
