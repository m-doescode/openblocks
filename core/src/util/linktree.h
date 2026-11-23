#pragma once

// https://stackoverflow.com/a/69133154/16255372

#include <algorithm>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace util {

// Indexable tree of Items joined by Links

template <typename _Item, typename _Link>
struct linktree {
private:
    std::map<_Item, std::set<_Item>> _childMap;
    std::map<_Item, std::pair<_Item, _Link>> _parentMap;
    std::optional<_Item> _root;

public:
    linktree() {}
    linktree(const _Item& root) { setRoot(root); }

    std::optional<_Item> root() { return _root; }
    void setRoot(const _Item& item) {
        setParent(item, std::nullopt);
        _root = item;
    }

    std::optional<std::pair<_Item, _Link>> parent(const _Item& item) {
        return _parentMap.count(item) > 0 ? _parentMap.at(item) : std::nullopt;
    }

    void setParent(const _Item& item, const std::nullopt_t&) {
        if (_parentMap.count(item) > 0) {
            auto& prevParent = _parentMap.at(item);

            _childMap[prevParent].erase(item);
            _parentMap.erase(item);
        }
    }

    void setParent(const _Item& item, const _Item& newParent,
                   const _Link& link) {
        if (_parentMap.count(item) > 0) {
            auto& prevParent = _parentMap.at(item);
            if (newParent && prevParent == newParent) return; // Already done

            _childMap[prevParent].erase(item);
            _parentMap.erase(item);
        }

        _childMap[newParent].insert(item);
        _parentMap[item] = std::make_pair(newParent, link);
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
        return items;
    }
};

} // namespace util