#pragma once
#include "GDIScrollModel.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>
namespace gdi_engine {
enum class SelectionMark { None, Partial, All };
constexpr SelectionMark selection_mark(std::size_t selected,std::size_t count) noexcept {
    return !selected||!count?SelectionMark::None:selected>=count?SelectionMark::All:SelectionMark::Partial;
}
struct ListRowExtent {int main=0,details=0;};
struct ListSpan {std::size_t first=0,end=0;};
// Heights in pixels. Rebuild only on data, width, DPI, font or expansion changes.
// One prefix offset per row plus the sentinel; no application data copied.
class ListMetrics {
    std::vector<int> offsets_{0};
public:
    bool rebuild(const ListRowExtent* rows,std::size_t count) {
        if(count&&!rows)return false;
        std::vector<int> next; if(count>=next.max_size())return false;
        next.reserve(count+1);next.push_back(0);
        std::int64_t total=0;
        for(std::size_t i=0;i<count;++i){if(rows[i].main<=0||rows[i].details<0)return false;
            total+=static_cast<std::int64_t>(rows[i].main)+rows[i].details;
            if(total>std::numeric_limits<int>::max())return false;
            next.push_back(static_cast<int>(total));}
        offsets_.swap(next);return true;
    }
    std::size_t size()const noexcept{return offsets_.size()-1;}
    int total()const noexcept{return offsets_.back();}
    int top(std::size_t index)const noexcept{return offsets_[std::min(index,size())];}
    int height(std::size_t index)const noexcept{return index<size()?offsets_[index+1]-offsets_[index]:0;}
    int clamp_scroll(int scroll,int viewport)const noexcept{return gdi_engine::clamp_scroll(scroll,total(),viewport);}
    std::size_t hit(int content_y)const noexcept{
        if(content_y<0||content_y>=total())return size();
        return static_cast<std::size_t>(std::upper_bound(offsets_.begin(),offsets_.end(),content_y)-offsets_.begin()-1);
    }
    ListSpan visible(int scroll,int viewport)const noexcept{
        if(viewport<=0||!size())return {};
        scroll=clamp_scroll(scroll,viewport);
        const auto end=static_cast<int>(std::min<std::int64_t>(total(),static_cast<std::int64_t>(scroll)+viewport));
        return {hit(scroll),static_cast<std::size_t>(std::lower_bound(offsets_.begin(),offsets_.end(),end)-offsets_.begin())};
    }
    int reveal(std::size_t index,int scroll,int viewport)const noexcept{
        scroll=clamp_scroll(scroll,viewport);if(index>=size()||viewport<=0)return scroll;
        if(height(index)>=viewport||top(index)<scroll)return clamp_scroll(top(index),viewport);
        if(static_cast<std::int64_t>(top(index+1))>static_cast<std::int64_t>(scroll)+viewport)return clamp_scroll(top(index+1)-viewport,viewport);
        return scroll;
    }
    ScrollThumb thumb(int scroll,int viewport,int minimum)const noexcept{
        return scroll_thumb(total(),viewport,scroll,viewport,minimum);
    }
    int scroll_from_thumb(int top_px,int viewport,int minimum)const noexcept{
        return gdi_engine::scroll_from_thumb(total(),viewport,top_px,viewport,minimum);
    }
};
}
namespace gdi_engine {
// Optional interaction state; index order is supplied by the host. Reset on reorder.
class ListSelection {
    std::vector<bool> checked_;
    std::size_t selected_=0,expanded_=0;
public:
    void reset(std::size_t count){checked_.assign(count,false);selected_=0;expanded_=count;}
    std::size_t count()const noexcept{return checked_.size();}
    std::size_t selected()const noexcept{return selected_;}
    SelectionMark mark()const noexcept{return selection_mark(selected_,count());}
    bool checked(std::size_t i)const noexcept{return i<count()&&checked_[i];}
    bool toggle(std::size_t i)noexcept{if(i>=count())return false;if(checked_[i]){checked_[i]=false;--selected_;}else{checked_[i]=true;++selected_;}return true;}
    void select_all(bool on)noexcept{std::fill(checked_.begin(),checked_.end(),on);selected_=on?count():0;}
    void toggle_all()noexcept{select_all(mark()!=SelectionMark::All);}
    std::size_t expanded()const noexcept{return expanded_;}
    bool toggle_expanded(std::size_t i)noexcept{if(i>=count())return false;expanded_=expanded_==i?count():i;return true;}
};
}
