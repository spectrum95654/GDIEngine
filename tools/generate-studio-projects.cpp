#include "GDIStudioEditing.hpp"
#include "GDIStudioProject.hpp"
#include <filesystem>
#include <fstream>
#include <codecvt>
#include <locale>
#include <iostream>
int main(int argc,char** argv){if(argc!=2)return 1;try{using namespace gdi_engine;auto root=std::filesystem::path(argv[1]);if(std::filesystem::exists(root))return 2;for(bool all:{false,true}){DesignDocument d;d.width=1024;d.height=768;for(int i=0;i<(all?design_kind_count:14);++i)if(!d.add(i,{(i%8)*126,(i/8)*92,120,88},design_kinds[i]))return 3;d.nodes.front().glyph=5;if(all){auto outer=d.add(64,{20,20,300,240},L"Nested group"),inner=d.add(64,{8,8,220,140},L"Child group",outer);if(!outer||!inner||!d.add(0,{8,8,100,32},L"Nested action",inner))return 3;}auto dir=root/(all?"all":"basic");for(auto& f:export_design_project(d)){auto file=dir/std::filesystem::path(f.path);std::filesystem::create_directories(file.parent_path());std::ofstream out(file,std::ios::binary);auto bytes=std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.to_bytes(f.content);out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));out.close();if(!out)return 4;}}return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 5;}}
