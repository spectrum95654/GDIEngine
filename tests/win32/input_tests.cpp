#include "GDIInput.hpp"
#include <commctrl.h>
#include <cassert>
using namespace gdi_engine;
int main(){
 auto parent=CreateWindowW(L"STATIC",L"test",WS_OVERLAPPEDWINDOW,50,50,400,300,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(parent);
 auto edit=create_input(parent,1,L"-2",true);assert(edit);assert((GetWindowLongPtrW(edit,GWL_STYLE)&(ES_CENTER|ES_RIGHT))==ES_LEFT);
 auto centered=create_input(parent,7,L"50",true,InputAlignment::Center);assert(centered);assert((GetWindowLongPtrW(centered,GWL_STYLE)&(ES_CENTER|ES_RIGHT))==ES_CENTER);auto centered_spin=attach_numeric_stepper(centered,8,0,100,1);assert(centered_spin);assert(place_numeric_stepper(centered,{10,90,200,122}));int centered_value=0;SendMessageW(centered,WM_KEYDOWN,VK_UP,0);assert(read_numeric_input(centered,0,100,centered_value)&&centered_value==51);DestroyWindow(centered);assert(!IsWindow(centered_spin));
 auto spin=attach_numeric_stepper(edit,2,-5,5,2);assert(spin);assert(is_gdi_stepper(spin)&&!is_gdi_stepper(edit)&&!is_gdi_stepper(nullptr));assert(!attach_numeric_stepper(edit,3,0,10));
 assert(place_numeric_stepper(edit,{10,10,200,42}));assert(!place_numeric_stepper(edit,{10,10,11,11}));
 int value=0;assert(read_numeric_input(edit,-5,5,value)&&value==-2);
 SendMessageW(edit,WM_KEYDOWN,VK_UP,0);assert(read_numeric_input(edit,-5,5,value)&&value==0);
 wchar_t klass[32]{};GetClassNameW(spin,klass,32);assert(!lstrcmpiW(klass,L"BUTTON"));SendMessageW(spin,BM_CLICK,0,0);assert(read_numeric_input(edit,-5,5,value)&&value==2);
 set_numeric_input(edit,4);SendMessageW(edit,WM_KEYDOWN,VK_UP,0);assert(read_numeric_input(edit,-5,5,value)&&value==5);
 SetWindowTextW(edit,L"bad");assert(!read_numeric_input(edit,-5,5,value));SendMessageW(edit,WM_KEYDOWN,VK_DOWN,0);assert(read_numeric_input(edit,-5,5,value)&&value==-2);
 EnableWindow(edit,FALSE);assert(!IsWindowEnabled(spin));SendMessageW(edit,WM_KEYDOWN,VK_UP,0);assert(read_numeric_input(edit,-5,5,value)&&value==-2);
 EnableWindow(edit,TRUE);assert(IsWindowEnabled(spin));SendMessageW(edit,EM_SETREADONLY,TRUE,0);SendMessageW(edit,WM_KEYDOWN,VK_UP,0);assert(read_numeric_input(edit,-5,5,value)&&value==-2);
 DestroyWindow(edit);assert(!IsWindow(spin));assert(!is_gdi_stepper(spin));auto decimal=create_input(parent,4,L"-1,25",false);assert(decimal);auto ds=attach_decimal_stepper(decimal,5,2,-200,200,25);assert(ds);assert(is_gdi_stepper(ds));assert(place_numeric_stepper(decimal,{10,50,200,82}));assert(read_decimal_input(decimal,2,-200,200,value)&&value==-125);SendMessageW(decimal,WM_KEYDOWN,VK_UP,0);assert(read_decimal_input(decimal,2,-200,200,value)&&value==-100);assert(set_decimal_input(decimal,2,199));SendMessageW(decimal,WM_KEYDOWN,VK_UP,0);assert(read_decimal_input(decimal,2,-200,200,value)&&value==200);auto search=create_search_input(parent,6,L"buscar");assert(search);wchar_t buf[16]{};assert(GetWindowTextW(search,buf,16)==6);DestroyWindow(parent);
}
