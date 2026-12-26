// Transform.hpp, 24/10/2026
#include <glm/mat4x4.hpp>

#include "ecs/Ecs.hpp"

struct TransformComponentRecord : public ComponentRecord<glm::mat4>
{
    void insertData() override;

    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
};
