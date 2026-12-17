// Transform.hpp, 24/10/2026
#include <glm/mat4x4.hpp>

#include "datatype/Ecs.hpp"

struct TransformComponentRecord : public ComponentRecord<glm::mat4>
{
    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
};
