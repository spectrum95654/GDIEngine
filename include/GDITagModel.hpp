#pragma once
#include <vector>
#include <string>
#include <algorithm>

namespace gdi_engine {
class TagModel {
    std::vector<std::wstring> tags_;

public:
    const std::vector<std::wstring> &tags() const noexcept {
        return tags_;
    }

    bool add(std::wstring v) {
        auto first = v.find_first_not_of(L" \t\r\n"), last = v.find_last_not_of(L" \t\r\n");
        if (first == std::wstring::npos || last - first >= 128 || tags_.size() >= 256)
            return false;
        v = v.substr(first, last - first + 1);
        if (std::find(tags_.begin(), tags_.end(), v) != tags_.end())
            return false;
        tags_.push_back(std::move(v));
        return true;
    }

    bool erase(std::size_t i) {
        if (i >= tags_.size())
            return false;
        tags_.erase(tags_.begin() + i);
        return true;
    }
};

inline std::vector<std::size_t> filter_commands(const std::vector<std::wstring> &labels,
                                                const std::wstring &query) {
    auto lower = [](std::wstring v) {
        for (auto &c : v)
            if (c >= L'A' && c <= L'Z')
                c += L'a' - L'A';
        return v;
    };
    std::vector<std::size_t> r;
    auto q = lower(query);
    for (std::size_t i = 0; i < labels.size(); ++i)
        if (lower(labels[i]).find(q) != std::wstring::npos)
            r.push_back(i);
    return r;
}
}
