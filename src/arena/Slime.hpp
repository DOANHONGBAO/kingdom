#pragma once
#include "arena/Run.hpp"

namespace arena {
struct SlimeImpact { float length, angle; };
SlimeImpact slimeTrace(const Run &,Vec,float angle,float radius);
}
