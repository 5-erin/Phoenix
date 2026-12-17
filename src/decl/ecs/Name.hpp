// Name.hpp, 12/11/2026
#pragma once

#include <string>

#include "datatype/Ecs.hpp"

struct NameComponentRecord : public ComponentRecord<std::string>
{
    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
};
