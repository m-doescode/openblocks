#pragma once

#include <type_traits>

// https://www.reddit.com/r/cpp/comments/1hw6a29/a_concept_for_is_specialization_of/

namespace __detail {
template <template <class...> class _Template, class... _Args>
void is_specialized_impl(const _Template<_Args...>&);
}

template <template <class...> class _Template, class _Type>
concept is_specialized = requires(const _Type& t) {
    __detail::is_specialized_impl<_Template>(t);
};