#pragma once

#include <memory>

// Helper to get shared object from this while inferring return type

namespace util {

template <typename _Type>
std::shared_ptr<_Type> shared(_Type* self) {
    return std::dynamic_pointer_cast<_Type>(self->shared_from_this());
}

} // namespace util