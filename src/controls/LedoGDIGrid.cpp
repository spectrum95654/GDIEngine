#include "LedoGDIGrid.hpp"
#include "LedoGDIAdvancedModel.hpp"
#include "LedoGDINumericModel.hpp"
#include "LedoGDIScrollBar.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include <cwchar>
#include <new>
#include <memory>
namespace ledo_gdi {
namespace {
constexpr UINT_PTR grid_id=0x5A2;
struct Grid {
 struct Col{wchar_t label[128]{};int logical=0;};
 struct Group{wchar_t label[128]{};int first=0,count=0;};std::unique_ptr<Group[]> groups;int group_count=0;
 std::unique_ptr<Col[]> cols;std::array<int,32> widths{};int n=0,rows=0,selected=-1,sort=-1,resize=-1,drag_x=0,drag_width=0;bool asc=true;
 RowSelection selection;bool multiple=false;int anchor=-1,column=0;
 GridEdit commit=nullptr;GridSpec spec=nullptr;GridChoicePicker picker=nullptr;GridEditSpec active_spec{};int edit_column=-1,editing_row=-1,editing_col=-1;HWND editor=nullptr;UINT_PTR edit_epoch=0;
 GridTreeInfo tree_info=nullptr;GridTreeToggle tree_toggle=nullptr;
 GridText text=nullptr;void* context=nullptr;GridViewport view{};ScrollBar vertical,horizontal;HFONT font=nullptr;
};
LRESULT CALLBACK proc(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
Grid* state(HWND h){DWORD_PTR p=0;return h&&GetWindowThreadProcessId(h,nullptr)==GetCurrentThreadId()&&GetWindowSubclass(h,proc,grid_id,&p)?reinterpret_cast<Grid*>(p):nullptr;}
unsigned dpi(HWND h){auto d=GetDpiForWindow(h);return std::clamp(d?d:96u,48u,768u);}
Theme theme(HWND h){return effective_window_theme(inherited_dark(h).value_or(false));}
COLORREF selected_ink(const Theme& t){return t.selected_text!=CLR_INVALID?t.selected_text:t.text;}
void cancel_editor(Grid& s){auto e=s.editor;++s.edit_epoch;s.editor=nullptr;s.editing_row=s.editing_col=-1;if(e&&IsWindow(e))DestroyWindow(e);}
void layout(HWND h,Grid& s){cancel_editor(s);RECT r{};GetClientRect(h,&r);auto d=dpi(h);int total=0;for(int i=0;i<s.n;++i){s.widths[i]=scale(s.cols[i].logical,d);total+=s.widths[i];}
 const int bar=scale(14,d);s.view=grid_viewport(r.right,r.bottom,total,s.rows,scale(s.group_count?52:28,d),scale(24,d),bar);
 auto t=theme(h);s.vertical.set_theme(t);s.horizontal.set_theme(t);
 s.vertical.place(s.view.width,s.view.header,s.view.body,d);s.horizontal.place(0,s.view.header+s.view.body,s.view.width,d);
 s.vertical.set_range(s.view.vertical?s.rows:0,s.view.vertical?std::max(1,s.view.rows):0);s.horizontal.set_range(s.view.horizontal?total:0,s.view.horizontal?s.view.width:0,scale(24,d));
 InvalidateRect(h,nullptr,FALSE);
}
void invalidate_row(HWND h,const Grid& s,int row){const int first=s.vertical.position();if(row<first||row>=grid_visible_end(first,s.rows,s.view.body,s.view.row))return;const int y=s.view.header+(row-first)*s.view.row;RECT r{0,y,s.view.width,std::min(y+s.view.row,s.view.header+s.view.body)};InvalidateRect(h,&r,FALSE);}
void select(HWND h,Grid& s,int row,bool notify){if(row< -1||row>=s.rows)return;const int old=s.selected,first=s.vertical.position();const bool changed=row!=old;if(changed&&s.editor)cancel_editor(s);s.selected=row;auto p=grid_visible_first(first,row,s.rows,s.view.rows);s.vertical.set_position(p);if(first!=s.vertical.position())InvalidateRect(h,nullptr,FALSE);else if(changed){invalidate_row(h,s,old);invalidate_row(h,s,row);}if(notify&&changed){GridNotification n{{h,static_cast<UINT_PTR>(GetDlgCtrlID(h)),LEDO_GDI_GRID_SELECTION},row,-1,s.asc};SendMessageW(GetParent(h),WM_NOTIFY,n.hdr.idFrom,reinterpret_cast<LPARAM>(&n));}}

void paint(HWND h,HDC dc,Grid& s){if(!dc)return;DcState guard(dc);if(!guard)return;RECT all{};GetClientRect(h,&all);auto t=theme(h);const auto ink=selected_ink(t);const auto d=dpi(h);DrawContext c(dc,d,t);c.background(all);auto f=s.font?s.font:static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
 const auto& g=s.view;const int off=s.horizontal.position(),pad=scale(7,d),first=s.vertical.position(),end=grid_visible_end(first,s.rows,g.body,g.row);
 RECT head{0,0,g.width,g.header};fill(dc,head,t.surface);IntersectClipRect(dc,0,0,g.width,g.header+g.body);
 const int group_height=s.group_count?std::min(g.header,scale(24,d)):0;
 for(int i=0;i<s.group_count;++i){const auto& group=s.groups[i];int left=-off;for(int j=0;j<group.first;++j)left+=s.widths[j];int right=left;for(int j=0;j<group.count;++j)right+=s.widths[group.first+j];RECT a{left,0,right,group_height};if(RectVisible(dc,&a)){c.text(a,group.label,f,t.text,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);fill(dc,{right-1,0,right,group_height},t.border);}}
 if(group_height>0)fill(dc,{0,group_height-1,g.width,group_height},t.border);
 int x=-off;for(int col=0;col<s.n;++col){int right=x+s.widths[col];RECT cell{x,group_height,right,g.header};if(RectVisible(dc,&cell)){RECT label{x+pad,group_height,right-pad-(s.sort==col?scale(12,d):0),g.header};c.text(label,s.cols[col].label,f,t.text);if(s.sort==col){int cx=right-pad-4,cy=(g.header+group_height)/2,n=scale(4,d);DcState pen(dc);if(pen){SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,t.text);int sign=s.asc?-1:1;POINT pts[]={{cx-n,cy-sign*n/2},{cx,cy+sign*n/2},{cx+n,cy-sign*n/2}};Polyline(dc,pts,3);}}fill(dc,{right-1,group_height,right,g.header},t.border);}x=right;}
 fill(dc,{0,g.header-1,g.width,g.header},t.border);
 for(int row=first;row<end;++row){const int top=g.header+(row-first)*g.row;RECT rr{0,top,g.width,std::min(g.header+g.body,top+g.row)};if(!RectVisible(dc,&rr))continue;bool active=s.multiple?s.selection.contains(row):row==s.selected;fill(dc,rr,active?t.selected:t.background);x=-off;
  for(int col=0;col<s.n;++col){int right=x+s.widths[col];RECT cell{x,top,right,rr.bottom};if(RectVisible(dc,&cell)){DcState clip(dc);if(!clip){x=right;continue;}IntersectClipRect(dc,cell.left,cell.top,cell.right,cell.bottom);wchar_t buffer[512]{};s.text(s.context,row,col,buffer,512);buffer[511]=0;RECT label{x+pad,top,right-pad,rr.bottom};
   if(col==0){if(s.multiple){int n=scale(12,d),cy=(top+rr.bottom)/2;RECT check{label.left,cy-n/2,label.left+n,cy-n/2+n};rounded(dc,check,scale(3,d),active?t.accent:t.surface,active?t.accent:t.border);if(active){DcState pen(dc);if(pen){SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,RGB(255,255,255));POINT pts[]={{check.left+2,cy},{check.left+n/3,cy+n/4},{check.right-2,cy-n/4}};Polyline(dc,pts,3);}}label.left+=scale(20,d);}
   if(s.tree_info){auto node=s.tree_info(s.context,row);label.left+=scale(14,d)*std::clamp(node.depth,0,64);if(node.branch){RECT b=label;b.right=b.left+scale(14,d);c.text(b,node.expanded?L"−":L"+",f,active?ink:t.text,DT_CENTER|DT_SINGLELINE|DT_VCENTER); }label.left+=scale(16,d);}}
   c.text(label,buffer,f,active?ink:t.text);}x=right;}
  fill(dc,{0,rr.bottom-1,g.width,rr.bottom},t.border);if(row==s.selected&&GetFocus()==h)DrawFocusRect(dc,&rr);
 }
}
int boundary(HWND h,Grid& s,int x){int p=-s.horizontal.position(),tol=scale(4,dpi(h));for(int i=0;i<s.n;++i){p+=s.widths[i];if(p>=0&&p<=s.view.width&&x>=p-tol&&x<=p+tol)return i;}return -1;}
bool finish_edit(HWND h,Grid& s,bool save){if(!s.editor)return false;if(save){wchar_t value[512]{};GetWindowTextW(s.editor,value,512);if(s.active_spec.kind==GridEditKind::Fixed){int units=0;if(!parse_fixed(value,s.active_spec.digits,units)||units<s.active_spec.minimum||units>s.active_spec.maximum)return false;}if(!s.commit||!s.commit(s.context,s.editing_row,s.editing_col,value))return false;}int row=s.editing_row;cancel_editor(s);invalidate_row(h,s,row);return true;}
LRESULT CALLBACK edit_proc(HWND e,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){auto h=GetParent(e);auto s=state(h);if(m==WM_NCDESTROY){RemoveWindowSubclass(e,edit_proc,id);return DefSubclassProc(e,m,w,l);}if(s&&s->editor==e){if(m==WM_GETDLGCODE&&l){auto msg=reinterpret_cast<MSG*>(l);if(msg->wParam==VK_RETURN||msg->wParam==VK_ESCAPE)return DLGC_WANTMESSAGE;}
 if(m==WM_KEYDOWN&&(w==VK_RETURN||w==VK_ESCAPE)){if(finish_edit(h,*s,w==VK_RETURN)&&IsWindow(h))SetFocus(h);return 0;}if(m==WM_KILLFOCUS){PostMessageW(h,WM_APP+0x71,reinterpret_cast<WPARAM>(e),static_cast<LPARAM>(s->edit_epoch));}}
 return DefSubclassProc(e,m,w,l);}
bool begin_edit(HWND h,Grid& s,int row,int col){if(!s.commit||row<0||row>=s.rows||col<0||col>=s.n||(s.edit_column>=0&&col!=s.edit_column))return false;cancel_editor(s);select(h,s,row,false);int x=-s.horizontal.position();for(int i=0;i<col;++i)x+=s.widths[i];int y=s.view.header+(row-s.vertical.position())*s.view.row;RECT r{std::max(0,x),y,std::min(s.view.width,x+s.widths[col]),std::min(s.view.header+s.view.body,y+s.view.row)};if(r.right-r.left<8||r.bottom-r.top<8)return false;auto spec=s.spec?s.spec(s.context,row,col):GridEditSpec{};if(spec.kind==GridEditKind::ReadOnly)return false;if(spec.kind==GridEditKind::Boolean){if(!s.commit(s.context,row,col,spec.checked?L"0":L"1"))return false;invalidate_row(h,s,row);return true;}if(spec.kind==GridEditKind::Choice){if(!s.picker||!spec.choices||spec.choice_count<1||spec.choice_count>4096)return false;POINT pt{r.left,r.bottom};ClientToScreen(h,&pt);int i=s.picker(h,pt,spec.choices,spec.choice_count,spec.selected);if(state(h)!=&s||i<0||i>=spec.choice_count||row>=s.rows||!s.commit)return false;auto current=s.spec?s.spec(s.context,row,col):GridEditSpec{};if(current.kind!=GridEditKind::Choice||!current.choices||i>=current.choice_count||!current.choices[i])return false;if(!s.commit(s.context,row,col,current.choices[i]))return false;invalidate_row(h,s,row);return true;}if(spec.kind==GridEditKind::Fixed&&(spec.digits>6||spec.minimum>spec.maximum))return false;s.active_spec=spec;wchar_t value[512]{};s.text(s.context,row,col,value,512);value[511]=0;auto e=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",value,WS_CHILD|WS_TABSTOP|ES_AUTOHSCROLL,r.left,r.top,r.right-r.left,r.bottom-r.top,h,reinterpret_cast<HMENU>(3),GetModuleHandleW(nullptr),nullptr);if(!e)return false;if(!SetWindowSubclass(e,edit_proc,1,0)){DestroyWindow(e);return false;}s.editor=e;s.editing_row=row;s.editing_col=col;SendMessageW(e,EM_SETLIMITTEXT,511,0);SendMessageW(e,WM_SETFONT,reinterpret_cast<WPARAM>(s.font?static_cast<HGDIOBJ>(s.font):GetStockObject(DEFAULT_GUI_FONT)),FALSE);ShowWindow(e,SW_SHOW);SetFocus(e);SendMessageW(e,EM_SETSEL,0,-1);return true;}
void choose(HWND h,Grid& s,int row,bool ctrl,bool shift,bool check){if(!s.multiple){select(h,s,row,true);return;}bool ok;if(shift&&s.anchor>=0)ok=s.selection.replace(std::min(s.anchor,row),std::max(s.anchor,row)+1);else if(ctrl||check){ok=s.selection.set(row,row+1,!s.selection.contains(row));s.anchor=row;}else{ok=s.selection.replace(row,row+1);s.anchor=row;}if(!ok)return;select(h,s,row,false);if((ctrl||check)&&!shift)invalidate_row(h,s,row);else InvalidateRect(h,nullptr,FALSE);GridNotification n{{h,static_cast<UINT_PTR>(GetDlgCtrlID(h)),LEDO_GDI_GRID_SELECTION},row,-1,s.asc};SendMessageW(GetParent(h),WM_NOTIFY,n.hdr.idFrom,reinterpret_cast<LPARAM>(&n));}
bool toggle_tree(HWND h,Grid& s,int row){if(!s.tree_info||!s.tree_toggle||row<0||row>=s.rows||!s.tree_info(s.context,row).branch)return false;int n=s.tree_toggle(s.context,row);if(n<0)return false;s.rows=n;s.selection.clear();s.anchor=-1;s.selected=row<n?row:-1;layout(h,s);return true;}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ref){auto s=reinterpret_cast<Grid*>(ref);
 if(m==WM_NCDESTROY){RemoveWindowSubclass(h,proc,id);delete s;return DefSubclassProc(h,m,w,l);}
 if(m==ledo_gdi_theme_changed()||m==WM_DPICHANGED_AFTERPARENT||m==WM_SETTINGCHANGE||m==WM_SYSCOLORCHANGE||m==WM_THEMECHANGED){layout(h,*s);return 0;}
 switch(m){case WM_ERASEBKGND:return 1;case WM_PAINT:{PaintScope p(h);paint(h,p.dc(),*s);return 0;}case WM_PRINTCLIENT:paint(h,reinterpret_cast<HDC>(w),*s);return 0;
 case WM_APP+0x71:if(s->editor==reinterpret_cast<HWND>(w)&&s->edit_epoch==static_cast<UINT_PTR>(l)&&GetFocus()!=s->editor)finish_edit(h,*s,false);return 0;
 case WM_CTLCOLOREDIT:if(reinterpret_cast<HWND>(l)==s->editor){auto dc=reinterpret_cast<HDC>(w);auto t=theme(h);SetTextColor(dc,t.text);SetBkColor(dc,t.surface);SetDCBrushColor(dc,t.surface);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}break;
 case WM_NCHITTEST:return HTCLIENT;case WM_SIZE:layout(h,*s);return 0;case WM_GETFONT:return reinterpret_cast<LRESULT>(s->font);case WM_SETFONT:s->font=reinterpret_cast<HFONT>(w);if(l)InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_GETDLGCODE:if(l){auto msg=reinterpret_cast<const MSG*>(l);if(msg->message==WM_KEYDOWN&&(msg->wParam==VK_F2||msg->wParam==VK_RETURN||msg->wParam==VK_SPACE||msg->wParam==VK_HOME||msg->wParam==VK_END||msg->wParam==VK_PRIOR||msg->wParam==VK_NEXT))return DLGC_WANTMESSAGE;}return DLGC_WANTARROWS;case WM_SETFOCUS:case WM_KILLFOCUS:InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_NOTIFY:if(l){auto n=reinterpret_cast<NMHDR*>(l);if(n->code==LEDO_GDI_SCROLL_CHANGED&&(n->hwndFrom==s->vertical.hwnd()||n->hwndFrom==s->horizontal.hwnd())){cancel_editor(*s);InvalidateRect(h,nullptr,FALSE);return 0;}}break;
 case WM_MOUSEWHEEL:if(s->vertical.wheel(GET_WHEEL_DELTA_WPARAM(w)))return 0;break;case WM_MOUSEHWHEEL:if(s->horizontal.wheel(GET_WHEEL_DELTA_WPARAM(w),true))return 0;break;
 case WM_SETCURSOR:if(LOWORD(l)==HTCLIENT){POINT p{};GetCursorPos(&p);ScreenToClient(h,&p);SetCursor(LoadCursorW(nullptr,s->resize>=0||(p.y<s->view.header&&boundary(h,*s,p.x)>=0)?IDC_SIZEWE:IDC_ARROW));return TRUE;}break;
 case WM_LBUTTONDBLCLK:{if(!IsWindowEnabled(h))return 0;int row=grid_row_at(s->view,GET_Y_LPARAM(l),s->vertical.position(),s->rows);int col=grid_column_at(s->widths.data(),s->n,GET_X_LPARAM(l),s->horizontal.position());begin_edit(h,*s,row,col);return 0;}
 case WM_LBUTTONDOWN:{if(!IsWindowEnabled(h))return 0;SetFocus(h);s=state(h);if(!s)return 0;const int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);if(x<0||x>=s->view.width)return 0;
  if(y>=0&&y<s->view.header){if(s->group_count&&y<scale(24,dpi(h)))return 0;int b=boundary(h,*s,x);if(b>=0){SetCapture(h);if(GetCapture()==h){s->resize=b;s->drag_x=x;s->drag_width=s->cols[b].logical;}return 0;}int col=grid_column_at(s->widths.data(),s->n,x,s->horizontal.position());if(col>=0){bool asc=col!=s->sort||!s->asc;GridNotification n{{h,static_cast<UINT_PTR>(GetDlgCtrlID(h)),LEDO_GDI_GRID_SORT},s->selected,col,asc};SendMessageW(GetParent(h),WM_NOTIFY,n.hdr.idFrom,reinterpret_cast<LPARAM>(&n));}return 0;}
  int row=grid_row_at(s->view,y,s->vertical.position(),s->rows);if(row>=0){s->column=std::max(0,grid_column_at(s->widths.data(),s->n,x,s->horizontal.position()));int rel=x+s->horizontal.position();if(s->tree_info&&s->column==0){auto node=s->tree_info(s->context,row);int start=scale(7+(s->multiple?20:0)+14*std::clamp(node.depth,0,64),dpi(h));if(rel>=start&&rel<start+scale(16,dpi(h))&&toggle_tree(h,*s,row))return 0;}choose(h,*s,row,(w&MK_CONTROL)!=0,(w&MK_SHIFT)!=0,s->column==0&&rel<scale(27,dpi(h)));}return 0;}
 case WM_MOUSEMOVE:if(s->resize>=0&&GetCapture()==h){const auto delta=MulDiv(GET_X_LPARAM(l)-s->drag_x,96,dpi(h));int width=std::clamp(s->drag_width+delta,24,8192);if(width!=s->cols[s->resize].logical){s->cols[s->resize].logical=width;layout(h,*s);}return 0;}break;
 case WM_LBUTTONUP:case WM_CANCELMODE:case WM_CAPTURECHANGED:s->resize=-1;if(GetCapture()==h)ReleaseCapture();return 0;
 case WM_KEYDOWN:if(s->rows&&IsWindowEnabled(h)){if((w==VK_LEFT||w==VK_RIGHT)&&!s->tree_info){s->column=std::clamp(s->column+(w==VK_LEFT?-1:1),0,s->n-1);return 0;}if(w==VK_F2||w==VK_RETURN){begin_edit(h,*s,s->selected,s->edit_column>=0?s->edit_column:s->column);return 0;}if(w==VK_SPACE&&s->multiple&&s->selected>=0){choose(h,*s,s->selected,true,false,false);return 0;}if(w=='A'&&s->multiple&&(GetKeyState(VK_CONTROL)&0x8000)){if(s->selection.replace(0,s->rows)){InvalidateRect(h,nullptr,FALSE);GridNotification n{{h,static_cast<UINT_PTR>(GetDlgCtrlID(h)),LEDO_GDI_GRID_SELECTION},s->selected,-1,s->asc};SendMessageW(GetParent(h),WM_NOTIFY,n.hdr.idFrom,reinterpret_cast<LPARAM>(&n));}return 0;}if((w==VK_LEFT||w==VK_RIGHT)&&s->tree_info&&s->selected>=0){auto node=s->tree_info(s->context,s->selected);if(node.branch&&node.expanded==(w==VK_LEFT))toggle_tree(h,*s,s->selected);return 0;}std::int64_t row=s->selected<0?0:s->selected;switch(w){case VK_UP:--row;break;case VK_DOWN:if(s->selected>=0)++row;break;case VK_PRIOR:row-=std::max(1,s->view.rows);break;case VK_NEXT:row+=std::max(1,s->view.rows);break;case VK_HOME:row=0;break;case VK_END:row=s->rows-1;break;default:return DefSubclassProc(h,m,w,l);}choose(h,*s,static_cast<int>(std::clamp<std::int64_t>(row,0,s->rows-1)),false,(GetKeyState(VK_SHIFT)&0x8000)!=0,false);return 0;}break;
 }
 return DefSubclassProc(h,m,w,l);
}
}
HWND create_grid(HWND parent,int id,const GridColumn* cols,int count,int rows,GridText text,void* context) noexcept {
 if(!parent||id<=0||id>65535||GetDlgItem(parent,id)||GetWindowThreadProcessId(parent,nullptr)!=GetCurrentThreadId()||!cols||count<1||count>32||rows<0||!text)return nullptr;
 auto s=new(std::nothrow) Grid;if(!s)return nullptr;s->cols.reset(new(std::nothrow) Grid::Col[count]);if(!s->cols){delete s;return nullptr;}s->n=count;s->rows=rows;s->text=text;s->context=context;
 for(int i=0;i<count;++i){if(cols[i].width<24||cols[i].width>8192){delete s;return nullptr;}s->cols[i].logical=cols[i].width;lstrcpynW(s->cols[i].label,cols[i].title?cols[i].title:L"",128);}
 auto h=CreateWindowExW(0,L"STATIC",L"Tabla de datos",WS_CHILD|WS_TABSTOP|WS_CLIPCHILDREN|SS_NOTIFY,0,0,1,1,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);if(!h){delete s;return nullptr;}
 auto t=theme(parent);if(!s->vertical.create(h,1,Axis::Vertical,t,false,false)||!s->horizontal.create(h,2,Axis::Horizontal,t,false,false)||!SetWindowSubclass(h,proc,grid_id,reinterpret_cast<DWORD_PTR>(s))){delete s;DestroyWindow(h);return nullptr;}
 s->font=reinterpret_cast<HFONT>(SendMessageW(parent,WM_GETFONT,0,0));layout(h,*s);ShowWindow(h,SW_SHOWNA);return h;
}
bool grid_set_rows(HWND h,int rows) noexcept {auto s=state(h);if(!s||rows<0||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return false;s->rows=rows;s->selection.trim(rows);if(s->anchor>=rows)s->anchor=-1;if(s->selected>=rows)s->selected=-1;layout(h,*s);return true;}
int grid_selection(HWND h) noexcept {auto s=state(h);return s?s->selected:-1;}
bool grid_select(HWND h,int row) noexcept {auto s=state(h);if(!s||row< -1||row>=s->rows||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return false;if(s->multiple){if(row<0)s->selection.clear();else if(!s->selection.replace(row,row+1))return false;s->anchor=row;InvalidateRect(h,nullptr,FALSE);}select(h,*s,row,false);return true;}
bool grid_set_sort(HWND h,int col,bool asc) noexcept {auto s=state(h);if(!s||col< -1||col>=s->n||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return false;s->sort=col;s->asc=asc;InvalidateRect(h,nullptr,FALSE);return true;}
bool grid_set_multiple(HWND h,bool multiple) noexcept {auto s=state(h);if(!s)return false;if(s->multiple==multiple)return true;if(multiple&&s->selected>=0&&!s->selection.replace(s->selected,s->selected+1))return false;if(!multiple)s->selection.clear();s->multiple=multiple;s->anchor=s->selected;InvalidateRect(h,nullptr,FALSE);return true;}
bool grid_row_selected(HWND h,int row) noexcept {auto s=state(h);return s&&row>=0&&row<s->rows&&(s->multiple?s->selection.contains(row):row==s->selected);}
std::int64_t grid_selected_count(HWND h) noexcept {auto s=state(h);return s?(s->multiple?s->selection.count():s->selected>=0?1:0):0;}
bool grid_select_range(HWND h,int first,int last,bool on) noexcept {auto s=state(h);if(!s||!s->multiple||first<0||last>s->rows||!s->selection.set(first,last,on))return false;InvalidateRect(h,nullptr,FALSE);return true;}
bool grid_set_editor(HWND h,GridEdit commit,int col) noexcept {auto s=state(h);if(!s||col< -1||col>=s->n)return false;cancel_editor(*s);s->commit=commit;s->edit_column=col;return true;}
bool grid_set_edit_spec(HWND h,GridSpec spec,GridChoicePicker picker) noexcept {auto s=state(h);if(!s)return false;cancel_editor(*s);s->spec=spec;s->picker=picker;return true;}
bool grid_begin_edit(HWND h,int row,int col) noexcept {auto s=state(h);return s&&begin_edit(h,*s,row,col);}
bool grid_end_edit(HWND h,bool commit) noexcept {auto s=state(h);return s&&finish_edit(h,*s,commit);}
bool grid_set_tree(HWND h,GridTreeInfo info,GridTreeToggle toggle) noexcept {auto s=state(h);if(!s||(info==nullptr)!=(toggle==nullptr))return false;s->tree_info=info;s->tree_toggle=toggle;InvalidateRect(h,nullptr,FALSE);return true;}
HWND create_property_grid(HWND p,int id,int rows,GridText text,GridEdit commit,void* context) noexcept {if(!commit)return nullptr;const GridColumn cols[]={{L"Propiedad",180},{L"Valor",180}};auto h=create_grid(p,id,cols,2,rows,text,context);if(h&&!grid_set_editor(h,commit,1)){DestroyWindow(h);return nullptr;}return h;}
bool grid_scroll_to(HWND h,int row) noexcept {auto s=state(h);if(!s||row<0||row>=s->rows)return false;int first=s->vertical.position();s->vertical.set_position(grid_visible_first(first,row,s->rows,s->view.rows));if(first!=s->vertical.position())InvalidateRect(h,nullptr,FALSE);return true;}

bool grid_visit_selection(HWND h,GridSelectionVisit visitor,void* context) noexcept {auto s=state(h);if(!s||!visitor)return false;if(!s->multiple)return s->selected<0||visitor(context,s->selected,s->selected+1);return s->selection.visit([&](int a,int b) noexcept{return visitor(context,a,b);});}

}

namespace ledo_gdi {
bool grid_set_header_groups(HWND h,const GridHeaderGroup* groups,int count) noexcept {auto s=state(h);if(!s||count<0||count>s->n||(count&&!groups))return false;std::unique_ptr<Grid::Group[]> next;if(count){next.reset(new(std::nothrow) Grid::Group[count]);if(!next)return false;int last=0;for(int i=0;i<count;++i){auto g=groups[i];if(g.first<last||g.first>=s->n||g.count<1||g.count>s->n-g.first)return false;last=g.first+g.count;next[i].first=g.first;next[i].count=g.count;lstrcpynW(next[i].label,g.label?g.label:L"",128);}}s->groups=std::move(next);s->group_count=count;layout(h,*s);return true;}
HWND create_matrix_grid(HWND parent,int id,const GridColumn* columns,int count,int rows,GridText text,GridEdit commit,void* context,const GridHeaderGroup* groups,int group_count) noexcept {if(!commit)return nullptr;auto h=create_grid(parent,id,columns,count,rows,text,context);if(h&&(!grid_set_editor(h,commit)||!grid_set_header_groups(h,groups,group_count))){DestroyWindow(h);return nullptr;}return h;}
}
