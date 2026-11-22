#pragma once

// https://stackoverflow.com/a/69133154/16255372

#include <algorithm>
#include <iterator>
#include <map>
#include <optional>
#include <set>

namespace util {

template <typename _Item>
struct hashtree {
private:
    std::map<_Item, std::set<_Item>> _childMap;
    std::map<_Item, _Item> _parentMap;
    std::optional<_Item> _root;

public:
    hashtree() {}

    std::optional<_Item> root() { return _root; }
    void setRoot(const _Item& item){
        setParent(item, std::nullopt);
        _root = item;
    }

    std::optional<_Item> parent(const _Item& item) {
        return _parentMap.count(item) > 0 ? _parentMap.at(item) : std::nullopt;
    }

    void setParent(const _Item& item,
                                   const std::optional<_Item>& newParent) {
        if (_parentMap.count(item) > 0) {
            auto& prevParent = _parentMap.at(item);
            if (newParent && prevParent == newParent.value())
                return; // Already done

            _childMap[prevParent].erase(item);
            _parentMap.erase(item);
        }

        if (newParent) {
            _childMap[newParent].insert(item);
            _parentMap[item] = newParent.value();
        }
    }

    std::optional<std::set<_Item>> children(const _Item& item) {
        if (_childMap.count(item) > 0) return _childMap[item];
        return std::nullopt;
    }

    std::set<_Item> all() {
        std::set<_Item> items;
        std::transform(_parentMap.begin(), _parentMap.end(),
                       std::inserter(items),
                       [](auto& it) { return it->first; });
    }
};

} // namespace util