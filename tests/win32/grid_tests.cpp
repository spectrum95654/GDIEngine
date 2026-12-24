#include "GDIGrid.hpp"
#include <cassert>
#include <cwchar>
using namespace gdi_engine;
struct Data{int reads=0,last=-1,edited=-1;bool typed=false;int pasted=0;bool checked=false;};
void text(void* ctx,int row,int col,wchar_t* out,int cap) noexcept{auto& d=*static_cast<Data*>(ctx);++d.reads;d.last=row;swprintf(out,cap,L"%d:%d",row,col);}
bool commit(void* ctx,int row,int col,const wchar_t* value) noexcept{auto& d=*static_cast<Data*>(ctx);if(col!=1||wcscmp(value,d.typed?L"12.50":L"nuevo"))return false;d.edited=row;return true;}
bool paste(void* ctx,int row,int col,int rows,int cols,const wchar_t* const* values) noexcept {if(row!=0||col!=0||rows!=2||cols!=2||wcscmp(values[3],L"4"))return false;++static_cast<Data*>(ctx)->pasted;return true;}
GridEditSpec protect(void*,int row,int col) noexcept {GridEditSpec s;if(row==1&&col==1)s.kind=GridEditKind::ReadOnly;return s;}
GridEditSpec fixed(void*,int,int) noexcept{GridEditSpec s;s.kind=GridEditKind::Fixed;s.digits=2;s.minimum=0;s.maximum=2000;return s;}
GridTreeNode node(void*,int row) noexcept{return {row==0?0:1,row==0,false,0};}
bool check(void* ctx,int row,bool value) noexcept{if(row!=0)return false;static_cast<Data*>(ctx)->checked=value;return true;}
int toggle(void*,int row) noexcept{return row==0?3:-1;}
int main(){
 auto p=CreateWindowW(L"STATIC",L"grid test",WS_OVERLAPPEDWINDOW,0,0,500,400,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(p);
 const GridColumn cols[]={{L"Uno",180},{L"Dos",160}};Data data;auto g=create_grid(p,1,cols,2,1000000,text,&data);assert(g);place(g,0,0,260,200);
 assert(grid_selection(g)==-1&&grid_select(g,999999));assert(grid_selection(g)==999999);assert(!grid_select(g,1000000));
 DibSurface dib;assert(dib.ensure(nullptr,300));SendMessageW(g,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dib.dc()),PRF_CLIENT);assert(data.reads>0&&data.reads<32&&data.last==999999);
 assert(grid_set_sort(g,0,true)&&!grid_set_sort(g,2,true));assert(grid_set_rows(g,2)&&grid_selection(g)==-1);assert(grid_select(g,0));SendMessageW(g,WM_KEYDOWN,VK_DOWN,0);assert(grid_selection(g)==1);
 assert(grid_set_multiple(g,true)&&grid_select_range(g,0,2,true)&&grid_selected_count(g)==2);
 assert(grid_select_range(g,0,1,false)&&!grid_row_selected(g,0)&&grid_row_selected(g,1));
 GridStyle modern;modern.circular_checks=true;modern.alternate=true;assert(grid_set_style(g,modern)&&grid_fit_columns(g));modern.selectable=false;assert(grid_set_style(g,modern)&&grid_selected_count(g)==0&&!grid_select(g,0));modern.selectable=true;assert(grid_set_style(g,modern));
 assert(grid_set_editor(g,commit,1));assert(grid_begin_edit(g,0,1));auto e=GetDlgItem(g,3);assert(e);SetWindowTextW(e,L"invalid");assert(!grid_end_edit(g,true));SetWindowTextW(e,L"nuevo");assert(grid_end_edit(g,true)&&data.edited==0&&!IsWindow(e));
 data.typed=true;assert(grid_set_edit_spec(g,fixed));assert(grid_begin_edit(g,0,1));e=GetDlgItem(g,3);SetWindowTextW(e,L"21.00");assert(!grid_end_edit(g,true));SetWindowTextW(e,L"12.50");assert(grid_end_edit(g,true));data.typed=false;assert(grid_set_edit_spec(g,nullptr));
 assert(grid_set_frozen_columns(g,1)&&grid_frozen_columns(g)==1&&!grid_set_frozen_columns(g,2));assert(grid_set_tree(g,node,toggle)&&grid_set_tree_check(g,check));assert(grid_select(g,0));SendMessageW(g,WM_KEYDOWN,VK_SPACE,0);assert(data.checked);SendMessageW(g,WM_KEYDOWN,VK_RIGHT,0);assert(grid_select(g,2));assert(grid_set_tree(g,nullptr,nullptr));
 const GridHeaderGroup groups[]={{L"CA",0,1},{L"Batería",1,1}},bad[]={{L"A",0,2},{L"B",1,1}};assert(grid_set_header_groups(g,groups,2)&&!grid_set_header_groups(g,bad,2));SendMessageW(g,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dib.dc()),PRF_CLIENT);assert(grid_set_header_groups(g,nullptr,0));auto matrix=create_matrix_grid(p,3,cols,2,3,text,commit,&data,groups,2);assert(matrix);place(matrix,0,0,260,200);assert(grid_select_cells(matrix,0,0,2,1));auto range=grid_cell_selection(matrix);assert(range.contains(0,0)&&range.contains(2,1));assert(!grid_select_cells(matrix,0,0,3,1)&&!grid_set_multiple(matrix,true));SendMessageW(matrix,WM_KEYDOWN,VK_LEFT,0);range=grid_cell_selection(matrix);assert(range.top==2&&range.bottom==2&&range.left==0&&range.right==0);assert(grid_set_paste(matrix,paste)&&grid_select_cells(matrix,0,0,0,0));const wchar_t input[]=L"1\t2\r\n3\t4";assert(grid_set_edit_spec(matrix,protect));assert(!grid_paste_text(matrix,input,8)&&data.pasted==0);assert(grid_set_edit_spec(matrix,nullptr));assert(grid_paste_text(matrix,input,8)&&data.pasted==1);assert(grid_cell_selection(matrix).contains(1,1));assert(!grid_paste_text(matrix,input,8)&&data.pasted==1);DestroyWindow(matrix);
 auto prop=create_property_grid(p,2,3,text,commit,&data);assert(prop);DestroyWindow(prop);
 auto process=GetCurrentProcess();GdiFlush();const auto gd=GetGuiResources(process,GR_GDIOBJECTS),us=GetGuiResources(process,GR_USEROBJECTS);for(int i=0;i<100;++i)SendMessageW(g,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dib.dc()),PRF_CLIENT);GdiFlush();assert(GetGuiResources(process,GR_GDIOBJECTS)==gd&&GetGuiResources(process,GR_USEROBJECTS)==us);
 DestroyWindow(p);assert(!IsWindow(g));
}
