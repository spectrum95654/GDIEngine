#!/usr/bin/env python3
"""Render documentation-only SVG from the actual C++ glyph geometry using a portable recording canvas. Requires a C++17 compiler; no Windows or GDIStudio."""
import re, pathlib, subprocess, tempfile, os, json, sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def enum(p,name):
 s=re.search(r'enum class '+name+r'\s*(?::[^\{]+)?\{([^}]+)\}',read(p)).group(1)
 s=re.sub(r'//[^\n]*','',s)
 return [x.strip().split('=')[0].strip() for x in s.split(',') if x.strip()]
def pp_all(s):return '\n'.join(l for l in s.splitlines() if not l.lstrip().startswith('#'))
families=[('Glyph','include/GDIEngine.hpp'),('PredatorGlyph','include/GDIPredator.hpp'),('ListGlyph','include/GDIList.hpp'),('ActionIcon','include/GDIActionGeometry.hpp')]
items={k:[v for v in enum(p,k) if v not in ('Count','Monitor','Ram')] for k,p in families}
# The compiler executes the source geometry, including loops and size branches.
mock=r'''
#include <iostream>
#include <initializer_list>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include "GDIActionGeometry.hpp"
#include "GDIProfileGeometry.hpp"
using namespace std;
using HDC=int;using COLORREF=unsigned;struct POINT{int x,y;};
namespace gdi_engine {
struct GlyphCanvas {int size,grid; ostream& out;
 GlyphCanvas(int s,int g,ostream& o):size(s),grid(g),out(o){}
 int size_pixels() const{return size;}
 void line(int x,int y,int a,int b){out<<"<path d='M"<<x<<","<<y<<" L"<<a<<","<<b<<"'/>";}
 void path(initializer_list<POINT> p){out<<"<polyline points='";for(auto a:p)out<<a.x<<","<<a.y<<" ";out<<"'/>";}
 void curve(int x,int y,initializer_list<POINT> p){out<<"<path d='M"<<x<<","<<y<<" C";for(auto a:p)out<<a.x<<","<<a.y<<" ";out<<"'/>";}
 void circle(int x,int y,int r){out<<"<circle cx='"<<x<<"' cy='"<<y<<"' r='"<<r<<"'/>";}
 void filled_circle(int x,int y,int r){out<<"<circle stroke='none' fill='currentColor' cx='"<<x<<"' cy='"<<y<<"' r='"<<r<<"'/>";}
 void solid(initializer_list<POINT> p){out<<"<polygon stroke='none' fill='currentColor' points='";for(auto a:p)out<<a.x<<","<<a.y<<" ";out<<"'/>";}
 void rounded(int l,int t,int r,int b,int rad){out<<"<rect x='"<<l<<"' y='"<<t<<"' width='"<<r-l<<"' height='"<<b-t<<"' rx='"<<rad/2.0<<"'/>";}
 void white_path(initializer_list<POINT> p){out<<"<g stroke='white'>";path(p);out<<"</g>";}
 void slash(){out<<"<path stroke='var(--paper,#fff)' stroke-width='8' d='M4,4 L44,44'/>";line(4,4,44,44);}
};
namespace detail {enum class IconFamily{Module,Emblem,Cooling,RgbDevice,RgbLabel,Power,Profile,Osd,PredatorExtra};struct Key{IconFamily f;unsigned i;int grid=24,stroke=2;};
template<class F> void cached_geometry(HDC,int x,int y,int size,Key k,COLORREF,COLORREF,F fn){if(size<=0)return;cout<<"<g transform='translate("<<x-size/2.0<<","<<y-size/2.0<<") scale("<<double(size)/k.grid<<")' stroke-width='"<<k.stroke<<"'>";GlyphCanvas c(size,k.grid,cout);fn(c);cout<<"</g>";}}
'''
for k,p in families[:3]:mock+='enum class '+k+'{'+','.join(items[k])+',Count};\n'
s=read('src/core/GDIEngine.cpp');mock+=pp_all(s[s.index('namespace {'):s.index('bool blit_mask')])+'}\n'
s=read('src/adapters/list/GDIList.cpp');a=re.search(r'auto\s+p\s*=\s*\[\]',s).start();b=a+re.search(r'\n\s*\};\s*//\s*White',s[a:]).start();mock+='void list_geometry(GlyphCanvas& c,ListGlyph icon){'+pp_all(s[a:b])+'}\n'
s=read('src/adapters/predator/PredatorGeometry.hpp');a=s.index('using action_geometry::ActionIcon');mock+='namespace predator_style {using detail::cached_geometry;using detail::IconFamily;constexpr COLORREF fg=1,bg=0;\n'+s[a:]
s=read('src/adapters/predator/GDIPredator.cpp');d=re.search(r'void\s+draw_predator',s).start();a=d+re.search(r'switch\s*\(\s*glyph\s*\)',s[d:]).start();mock+='namespace ps=predator_style;\nvoid predator_geometry_doc(HDC dc,int cx,int cy,int size,PredatorGlyph glyph,COLORREF ink,COLORREF paper,unsigned battery_percent){'+pp_all(s[a:])
# main outside namespace gdi_engine
mock+='\nint main(){using namespace gdi_engine;for(int size:{16,24,48}){\n'
for family, names in items.items():
 for n in names:
  mock+='cout<<"'+family+'::'+n+'|"<<size<<"|<svg xmlns=\'http://www.w3.org/2000/svg\' viewBox=\'0 0 "<<size<<" "<<size<<"\' fill=\'none\' stroke=\'currentColor\' stroke-linecap=\'round\' stroke-linejoin=\'round\'>";'
  if family=='PredatorGlyph':mock+=f'predator_geometry_doc(1,size/2,size/2,size,PredatorGlyph::{n},1,0,72);'
  else:
   call={'Glyph':f'geometry(c,Glyph::{n})','ListGlyph':f'list_geometry(c,ListGlyph::{n})','ActionIcon':f'action_geometry::action_glyph(c,action_geometry::ActionIcon::{n})'}[family]
   mock+='cout<<"<g transform=\'scale("<<double(size)/24<<")\' stroke-width=\'2\'>";{GlyphCanvas c(size,24,cout);'+call+';}cout<<"</g>";'
  mock+='cout<<"</svg>\\n";\n'
mock+='}}\n'
with tempfile.TemporaryDirectory() as td:
 src=pathlib.Path(td)/'glyph.cpp';exe=pathlib.Path(td)/'glyph';src.write_text(mock)
 subprocess.run([os.environ.get('CXX','c++'),'-std=c++17','-I'+str(ROOT/'include'),str(src),'-o',str(exe)],check=True)
 data={}
 for line in subprocess.check_output([str(exe)],text=True).splitlines():
  name,size,svg=line.split('|',2);data.setdefault(name,{})[size]=svg
 print(json.dumps(data,ensure_ascii=False))
