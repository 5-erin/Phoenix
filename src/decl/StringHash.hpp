// StringHash.hpp, 30/12/2026
// https://reddit.com/r/cpp_questions/s/qMqjnzHvXC

#pragma once

#include <string>

template<typename ...Bases>
struct MakeHashTransparent : Bases...
{
    using is_transparent = void;
    using Bases::operator() ...;
};

using StringHash = MakeHashTransparent<
    std::hash<std::string>,
    std::hash<std::string_view>
>;
