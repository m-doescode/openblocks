#pragma once

namespace util {

// From boost::noncopyable
struct nocopy {
protected:
    nocopy() {}
    ~nocopy() {}
private:
    nocopy(const nocopy&);
    const nocopy& operator=(const nocopy&);
};
} // namespace util