#pragma once

#include <kotek.core.defines.static.math/include/kotek_core_defines_static_math.h>
#include <kotek.core.types.numerics/include/kotek_core_types_numerics.h>
#include <kotek.core.defines_dependent.assert/include/kotek_core_defines_dependent_assert.h>

#include <cmath>

#ifdef KOTEK_USE_MATH_LIBRARY_GLM
	#define GLM_ENABLE_EXPERIMENTAL
	#include <glm/glm.hpp>
	#include <glm/gtx/quaternion.hpp>
	#include <glm/gtc/type_ptr.hpp>
#elif defined(KOTEK_USE_MATH_LIBRARY_DXM) // todo: when you use dxm you should re-write their code to column-based order since it is row-based and other math libraries if they have different order compared to columns then change to column-major
	#include <DirectXMath.h>
#elif defined(KOTEK_USE_MATH_LIBRARY_OWN)
	// kotek's own dependency-free backend: backing POD types + scalar
	// implementations of every operation the GLM/DXM branches use
	#include "kotek_std_math_own.h"
#else
	#error unknown math library
#endif

#include <limits>

#undef min
#undef max

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK
KOTEK_BEGIN_NAMESPACE_MATH

const float kEpsilon_Float =
	std::numeric_limits<float>::epsilon();
const double kEpsilon_Double =
	std::numeric_limits<double>::epsilon();
const long double kEpsilon_LongDouble =
	std::numeric_limits<long double>::epsilon();

// @ minimal positive
const float kMin_Float = std::numeric_limits<float>::min();
const double kMin_Double =
	std::numeric_limits<double>::min();
const long double kMin_LongDouble =
	std::numeric_limits<long double>::min();

const float kMax_Float = std::numeric_limits<float>::max();
const double kMax_Double =
	std::numeric_limits<double>::max();
const long double kMax_LongDouble =
	std::numeric_limits<long double>::max();

/// Scalar math entry points for consumers; backend CRT calls stay here.
template<typename Type>
inline Type sqrt(Type value)
{
	return std::sqrt(value);
}

#ifdef KOTEK_USE_NOT_CUSTOM_LIBRARY
using std::acos;
using std::asin;
using std::atan;
using std::atan2;
using std::ceil;
using std::cos;
using std::exp;
using std::fabs;
using std::floor;
using std::fmod;
using std::isfinite;
using std::isinf;
using std::isnan;
using std::log;
using std::log10;
using std::log2;
using std::pow;
using std::round;
using std::sin;
using std::tan;
using std::trunc;
#endif

/// <summary>
/// when you initialized matrixxf_const_view_t or
/// matrixxf_view_t but you try to access field that doesn't
/// exist due to limit of row count like you passed 4x2 matrix
/// (4 columns and 2 rows) but you try to access element by
/// [3][2] like on third row but there's no third row and since
/// we need to return some invalid value...
/// </summary>
const float kInvalidRowAccessOutOfRange = 0.0f;

using math_id_t = unsigned int;

using base_decimal_t = float;

struct matrixnf_view_t;
struct matrixnf_const_view_t;

struct vectornf_view_t;
struct vectornf_const_view_t;


class vector4f;
class vector3f;
class vector2f;
class vector1f;

class matrix2x2f;
class matrix3x3f;
class matrix4x4f;

// TODO: provide separation for float and double base types
// without switching user defines what he needs and he can
// choose what part to disable like disable double or float
// implementation
#ifdef KOTEK_USE_MATH_LIBRARY_GLM
using base_vec1_t = glm::vec1;
using base_vec2_t = glm::vec2;
using base_vec3_t = glm::vec3;
using base_vec4_t = glm::vec4;

using base_mat2x2_t = glm::mat2x2;
using base_mat3x3_t = glm::mat3x3;
using base_mat4x4_t = glm::mat4x4;

using base_quat_t = glm::quat;
#elif defined(KOTEK_USE_MATH_LIBRARY_DXM)
using base_vec1_t = base_decimal_t;
using base_vec2_t = DirectX::XMFLOAT2;
using base_vec3_t = DirectX::XMFLOAT3;
using base_vec4_t = DirectX::XMFLOAT4;

using base_mat2x2_t = DirectX::XMFLOAT3X3;
using base_mat3x3_t = DirectX::XMFLOAT3X3;
using base_mat4x4_t = DirectX::XMFLOAT4X4;

using base_quat_t = base_vec4_t;
#elif defined(KOTEK_USE_MATH_LIBRARY_OWN)
using base_vec1_t = base_decimal_t;
using base_vec2_t = vec2;
using base_vec3_t = vec3;
using base_vec4_t = vec4;

using base_mat2x2_t = mat2x2;
using base_mat3x3_t = mat3x3;
using base_mat4x4_t = mat4x4;

using base_quat_t = quat;
#else
	#error unknown math library
#endif

KOTEK_END_NAMESPACE_MATH

#ifdef KOTEK_USE_NOT_CUSTOM_LIBRARY
using KUN_KOTEK KUN_KTK KUN_MATH acos;
using KUN_KOTEK KUN_KTK KUN_MATH asin;
using KUN_KOTEK KUN_KTK KUN_MATH atan;
using KUN_KOTEK KUN_KTK KUN_MATH atan2;
using KUN_KOTEK KUN_KTK KUN_MATH ceil;
using KUN_KOTEK KUN_KTK KUN_MATH cos;
using KUN_KOTEK KUN_KTK KUN_MATH exp;
using KUN_KOTEK KUN_KTK KUN_MATH fabs;
using KUN_KOTEK KUN_KTK KUN_MATH floor;
using KUN_KOTEK KUN_KTK KUN_MATH fmod;
using KUN_KOTEK KUN_KTK KUN_MATH isfinite;
using KUN_KOTEK KUN_KTK KUN_MATH isinf;
using KUN_KOTEK KUN_KTK KUN_MATH isnan;
using KUN_KOTEK KUN_KTK KUN_MATH log;
using KUN_KOTEK KUN_KTK KUN_MATH log10;
using KUN_KOTEK KUN_KTK KUN_MATH log2;
using KUN_KOTEK KUN_KTK KUN_MATH pow;
using KUN_KOTEK KUN_KTK KUN_MATH round;
using KUN_KOTEK KUN_KTK KUN_MATH sin;
using KUN_KOTEK KUN_KTK KUN_MATH sqrt;
using KUN_KOTEK KUN_KTK KUN_MATH tan;
using KUN_KOTEK KUN_KTK KUN_MATH trunc;
#endif

KOTEK_END_NAMESPACE_KTK

namespace math = KUN_KOTEK KUN_KTK KN_MATH;

KOTEK_END_NAMESPACE_KOTEK