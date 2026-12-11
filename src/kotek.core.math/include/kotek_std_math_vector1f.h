#pragma once

#include "kotek_std_alias_math.h"
#include "kotek_std_math_vectornf_view.h"
#include "kotek_std_math_vectornf_const_view.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK
KOTEK_BEGIN_NAMESPACE_MATH

class vector1f
{
public:
	vector1f(void);
	vector1f(float x);
	vector1f(float* p_arr1, math_id_t size = 1);
	vector1f(const float* p_arr1, math_id_t size = 1);
	vector1f(const vectornf_view_t& view);
	vector1f(const vectornf_const_view_t& view);
	vector1f(const vector1f& data);

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	vector1f(float x, float y);
	vector1f(float x, float y, float z);
	vector1f(float x, float y, float z, float w);
	vector1f(const matrix2x2f& data);
	vector1f(const matrix3x3f& data);
	vector1f(const matrix4x4f& data);
	vector1f(const vector2f& data);
	vector1f(const vector3f& data);
	vector1f(const vector4f& data);
	vector1f(const matrixnf_view_t& view);
	vector1f(const matrixnf_const_view_t& view);
#endif

#ifdef KOTEK_USE_MATH_LIBRARY_DXM

#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	vector1f(const base_vec1_t& data);
#endif

	~vector1f() = default;

	vector1f& operator=(const vector1f& data);
	vector1f& operator=(const vectornf_view_t& data);
	vector1f& operator=(const vectornf_const_view_t& data);

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	vector1f& operator=(const vector2f& data);
	vector1f& operator=(const vector3f& data);
	vector1f& operator=(const vector4f& data);
	vector1f& operator=(const matrix2x2f& data);
	vector1f& operator=(const matrix3x3f& data);
	vector1f& operator=(const matrix4x4f& data);
	vector1f& operator=(const matrixnf_view_t& data);
	vector1f& operator=(const matrixnf_const_view_t& data);
#endif

	vector1f& operator+=(float value);
	vector1f& operator+=(const vector1f& data);
	vector1f& operator+=(const vectornf_view_t& view);
	vector1f& operator+=(const vectornf_const_view_t& view);

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	vector1f& operator+=(const vector2f& data);
	vector1f& operator+=(const vector3f& data);
	vector1f& operator+=(const vector4f& data);
	vector1f& operator+=(const matrix2x2f& data);
	vector1f& operator+=(const matrix3x3f& data);
	vector1f& operator+=(const matrix4x4f& data);
	vector1f& operator+=(const matrixnf_view_t& view);
	vector1f& operator+=(const matrixnf_const_view_t& view);
#endif

#ifdef KOTEK_USE_MATH_LIBRARY_DXM

#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	vector1f& operator+=(const base_vec1_t& data);
#endif

	vector1f& operator-=(float value);

	vector1f& operator-=(const vector1f& data);
	vector1f& operator-=(const vectornf_view_t& view);
	vector1f& operator-=(const vectornf_const_view_t& view);

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	vector1f& operator-=(const vector2f& data);
	vector1f& operator-=(const vector3f& data);
	vector1f& operator-=(const vector4f& data);
	vector1f& operator-=(const matrix2x2f& data);
	vector1f& operator-=(const matrix3x3f& data);
	vector1f& operator-=(const matrix4x4f& data);
	vector1f& operator-=(const matrixnf_view_t& view);
	vector1f& operator-=(const matrixnf_const_view_t& view);
#endif

#ifdef KOTEK_USE_MATH_LIBRARY_DXM

#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	vector1f& operator-=(const base_vec1_t& data);
#endif

	vector1f& operator*=(float value);

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	vector1f& operator*=(const matrix2x2f& data);
	vector1f& operator*=(const matrix3x3f& data);
	vector1f& operator*=(const matrix4x4f& data);
	vector1f& operator*=(const matrixnf_view_t& view);
	vector1f& operator*=(const matrixnf_const_view_t& view);
	vector1f& operator*=(const vector2f& data);
	vector1f& operator*=(const vector3f& data);
	vector1f& operator*=(const vector4f& data);
#endif

	vector1f& operator*=(const vectornf_view_t& view);
	vector1f& operator*=(const vectornf_const_view_t& view);
	vector1f& operator*=(const vector1f& data);

#ifdef KOTEK_USE_MATH_LIBRARY_DXM

#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	vector1f& operator*=(const base_vec1_t& data);
#endif

	vector1f& operator/=(float value);
#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	vector1f& operator/=(const matrix2x2f& data);
	vector1f& operator/=(const matrix3x3f& data);
	vector1f& operator/=(const matrix4x4f& data);
	vector1f& operator/=(const matrixnf_view_t& view);
	vector1f& operator/=(const matrixnf_const_view_t& view);
	vector1f& operator/=(const vector2f& data);
	vector1f& operator/=(const vector3f& data);
	vector1f& operator/=(const vector4f& data);
#endif
	vector1f& operator/=(const vectornf_view_t& view);
	vector1f& operator/=(const vectornf_const_view_t& view);
	vector1f& operator/=(const vector1f& data);

#ifdef KOTEK_USE_MATH_LIBRARY_DXM

#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	vector1f& operator/=(const base_vec1_t& data);
#endif

	vector1f& operator%=(float value) noexcept;

	vector1f& operator%=(const vector1f& data) noexcept;

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	vector1f& operator%=(const vector2f& data) noexcept;
	vector1f& operator%=(const vector3f& data) noexcept;
	vector1f& operator%=(const vector4f& data) noexcept;
	vector1f& operator%=(const matrix2x2f& data) noexcept;
	vector1f& operator%=(const matrix3x3f& data) noexcept;
	vector1f& operator%=(const matrix4x4f& data) noexcept;
	vector1f& operator%=(const matrixnf_view_t& view) noexcept;
	vector1f& operator%=(const matrixnf_const_view_t& view
	) noexcept;
#endif
	vector1f& operator%=(const vectornf_view_t& view) noexcept;
	vector1f& operator%=(const vectornf_const_view_t& view
	) noexcept;

#ifdef KOTEK_USE_MATH_LIBRARY_DXM
#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	vector1f& operator%=(const base_vec1_t& data) noexcept;
#endif

	vector1f operator+() const noexcept;

	vector1f operator-() const noexcept;

	bool operator==(const vector1f& data) const noexcept;
	bool operator==(const vectornf_view_t& view) const noexcept;
	bool operator==(const vectornf_const_view_t& view
	) const noexcept;

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	bool operator==(const vector2f& data) const noexcept;
	bool operator==(const vector3f& data) const noexcept;
	bool operator==(const vector4f& data) const noexcept;
	bool operator==(const matrix2x2f& data) const noexcept;
	bool operator==(const matrix3x3f& data) const noexcept;
	bool operator==(const matrix4x4f& data) const noexcept;
	bool operator==(const matrixnf_view_t& view) const noexcept;
	bool operator==(const matrixnf_const_view_t& view
	) const noexcept;
#endif

	bool operator!=(const vector1f& data) const noexcept;
	bool operator!=(const vectornf_view_t& view) const noexcept;
	bool operator!=(const vectornf_const_view_t& view
	) const noexcept;

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
	bool operator!=(const vector2f& data) const noexcept;
	bool operator!=(const vector3f& data) const noexcept;
	bool operator!=(const vector4f& data) const noexcept;
	bool operator!=(const matrix2x2f& data) const noexcept;
	bool operator!=(const matrix3x3f& data) const noexcept;
	bool operator!=(const matrix4x4f& data) const noexcept;
	bool operator!=(const matrixnf_view_t& view) const noexcept;
	bool operator!=(const matrixnf_const_view_t& view
	) const noexcept;
#endif

	float operator[](math_id_t index) const;

	float& operator[](math_id_t index);

#ifdef KOTEK_USE_MATH_LIBRARY_DXM
	operator DirectX::XMVECTOR() const noexcept;
#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
#endif

	float
	e(math_id_t column_id, math_id_t row_id) const noexcept;
	float& e(math_id_t column_id, math_id_t row_id) noexcept;

	float x(void) const noexcept;
	float& x(void) noexcept;

	vectornf_view_t c(math_id_t column_id) noexcept;
	vectornf_const_view_t c(math_id_t column_id) const noexcept;

	const float* data(void) const noexcept;

	float* data(void) noexcept;

	void set(float x) noexcept;

	math_id_t size_of(void) noexcept;
	math_id_t get_column_count(void) const noexcept;
	math_id_t get_row_count(void) const noexcept;

	vector1f& Set_Base(const base_vec1_t& data) noexcept;

	base_vec1_t& Get_Base(void) noexcept;
	const base_vec1_t& Get_Base(void) const noexcept;

private:
	base_vec1_t m_base;
};

inline vector1f
operator+(const vector1f& a, const vector1f& b) noexcept
{
#ifdef KOTEK_USE_MATH_LIBRARY_DXM
	DirectX::XMVECTOR v1 = a;
	DirectX::XMVECTOR v2 = b;
	auto temp = DirectX::XMVectorAdd(v1, v2);

	vector1f result;
	float value;
	DirectX::XMStoreFloat(&value, temp);

	result.x() = value;

	return result;
#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	return (a.Get_Base() + b.Get_Base());
#elif defined(KOTEK_USE_MATH_LIBRARY_OWN)
	return vector1f(a.Get_Base() + b.Get_Base());
#else
	#error unknown math library
#endif
}

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
inline vector1f operator+(
	const vector1f& left, const matrixnf_view_t& view
) noexcept
{
	return vector1f();
}

inline vector1f operator+(
	const matrixnf_view_t& view, const vector1f& right
) noexcept
{
	return vector1f();
}

inline vector1f operator+(
	const vector1f& left, const matrixnf_const_view_t& view
) noexcept
{
	return vector1f();
}

inline vector1f operator+(
	const matrixnf_const_view_t& view, const vector1f& right
) noexcept
{
	return vector1f();
}
#endif

inline vector1f operator+(
	const vector1f& left, const vectornf_view_t& view
) noexcept
{
	return vector1f(left.x() + view.x());
}

inline vector1f operator+(
	const vectornf_view_t& view, const vector1f& right
) noexcept
{
	return vector1f(view.x() + right.x());
}

inline vector1f operator+(
	const vector1f& left, const vectornf_const_view_t& view
) noexcept
{
	return vector1f(left.x() + view.x());
}

inline vector1f operator+(
	const vectornf_const_view_t& view, const vector1f& right
) noexcept
{
	return vector1f(view.x() + right.x());
}

inline vector1f
operator-(const vector1f& a, const vector1f& b) noexcept
{
#ifdef KOTEK_USE_MATH_LIBRARY_DXM
	DirectX::XMVECTOR v1 = a;
	DirectX::XMVECTOR v2 = b;
	auto temp = DirectX::XMVectorSubtract(v1, v2);

	vector1f result;
	float value;
	DirectX::XMStoreFloat(&value, temp);

	result.x() = value;

	return result;
#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	return (a.Get_Base() - b.Get_Base());
#elif defined(KOTEK_USE_MATH_LIBRARY_OWN)
	return vector1f(a.Get_Base() - b.Get_Base());
#else
	#error unknown math library
#endif
}

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
inline vector1f operator-(
	const vector1f& left, const matrixnf_view_t& view
) noexcept
{
	return vector1f();
}

inline vector1f operator-(
	const matrixnf_view_t& view, const vector1f& right
) noexcept
{
	return vector1f();
}

inline vector1f operator-(
	const vector1f& left, const matrixnf_const_view_t& view
) noexcept
{
	return vector1f();
}

inline vector1f operator-(
	const matrixnf_const_view_t& view, const vector1f& right
) noexcept
{
	return vector1f();
}
#endif

inline vector1f operator-(
	const vector1f& left, const vectornf_view_t& view
) noexcept
{
	return vector1f(left.x() - view.x());
}

inline vector1f operator-(
	const vectornf_view_t& view, const vector1f& right
) noexcept
{
	return vector1f(view.x() - right.x());
}

inline vector1f operator-(
	const vector1f& left, const vectornf_const_view_t& view
) noexcept
{
	return vector1f(left.x() - view.x());
}

inline vector1f operator-(
	const vectornf_const_view_t& view, const vector1f& right
) noexcept
{
	return vector1f(view.x() - right.x());
}

inline vector1f
operator*(const vector1f& a, const vector1f& b) noexcept
{
#ifdef KOTEK_USE_MATH_LIBRARY_DXM
	DirectX::XMVECTOR v1 = a;
	DirectX::XMVECTOR v2 = b;
	auto temp = DirectX::XMVectorMultiply(v1, v2);

	vector1f result;
	float value;

	DirectX::XMStoreFloat(&value, temp);

	result.x() = value;

	return result;
#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	return (a.Get_Base() * b.Get_Base());
#elif defined(KOTEK_USE_MATH_LIBRARY_OWN)
	return vector1f(a.Get_Base() * b.Get_Base());
#else
	#error unknown math library
#endif
}

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
inline vector1f operator*(
	const vector1f& left, const matrixnf_view_t& view
) noexcept
{
	return vector1f();
}

inline vector1f operator*(
	const matrixnf_view_t& view, const vector1f& right
) noexcept
{
	return vector1f();
}

inline vector1f operator*(
	const vector1f& left, const matrixnf_const_view_t& view
) noexcept
{
	return vector1f();
}

inline vector1f operator*(
	const matrixnf_const_view_t& view, const vector1f& right
) noexcept
{
	return vector1f();
}
#endif

inline vector1f operator*(
	const vector1f& left, const vectornf_view_t& view
) noexcept
{
	return vector1f(left.x() * view.x());
}

inline vector1f operator*(
	const vectornf_view_t& view, const vector1f& right
) noexcept
{
	return vector1f(view.x() * right.x());
}

inline vector1f operator*(
	const vector1f& left, const vectornf_const_view_t& view
) noexcept
{
	return vector1f(left.x() * view.x());
}

inline vector1f operator*(
	const vectornf_const_view_t& view, const vector1f& right
) noexcept
{
	return vector1f(view.x() * right.x());
}

inline vector1f operator*(const vector1f& a, float b) noexcept
{
#ifdef KOTEK_USE_MATH_LIBRARY_DXM
	DirectX::XMVECTOR v1 = a;
	auto temp = DirectX::XMVectorScale(v1, b);

	vector1f result;
	float value;

	DirectX::XMStoreFloat(&value, temp);

	result.x() = value;

	return result;
#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	return (a.Get_Base() * b);
#elif defined(KOTEK_USE_MATH_LIBRARY_OWN)
	return vector1f(a.Get_Base() * b);
#else
	#error unknown math library
#endif
}

inline vector1f operator*(float a, const vector1f& b) noexcept
{
	return operator*(b, a);
}

inline vector1f
operator/(const vector1f& a, const vector1f& b) noexcept
{
#ifdef KOTEK_USE_MATH_LIBRARY_DXM
	DirectX::XMVECTOR v1 = a;
	DirectX::XMVECTOR v2 = b;
	auto temp = DirectX::XMVectorDivide(v1, v2);

	vector1f result;
	float value;

	DirectX::XMStoreFloat(&value, temp);

	result.x() = value;

	return result;
#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	return (a.Get_Base() / b.Get_Base());
#elif defined(KOTEK_USE_MATH_LIBRARY_OWN)
	return vector1f(a.Get_Base() / b.Get_Base());
#else
	#error unknown math library
#endif
}

#ifdef KOTEK_USE_MATH_LIBRARY_IMPLICIT_CASTING
inline vector1f operator/(
	const vector1f& left, const matrixnf_view_t& view
) noexcept
{
	return vector1f();
}

inline vector1f operator/(
	const matrixnf_view_t& view, const vector1f& right
) noexcept
{
	return vector1f();
}

inline vector1f operator/(
	const vector1f& left, const matrixnf_const_view_t& view
) noexcept
{
	return vector1f();
}

inline vector1f operator/(
	const matrixnf_const_view_t& view, const vector1f& right
) noexcept
{
	return vector1f();
}
#endif

inline vector1f operator/(
	const vector1f& left, const vectornf_view_t& view
) noexcept
{
	return vector1f(left.x() / view.x());
}

inline vector1f operator/(
	const vectornf_view_t& view, const vector1f& right
) noexcept
{
	return vector1f(view.x() / right.x());
}

inline vector1f operator/(
	const vector1f& left, const vectornf_const_view_t& view
) noexcept
{
	return vector1f(left.x() / view.x());
}

inline vector1f operator/(
	const vectornf_const_view_t& view, const vector1f& right
) noexcept
{
	return vector1f(view.x() / right.x());
}

inline vector1f operator/(const vector1f& a, float b) noexcept
{
#ifdef KOTEK_USE_MATH_LIBRARY_DXM
	DirectX::XMVECTOR v1 = a;
	auto temp = DirectX::XMVectorScale(v1, 1.f / b);

	vector1f result;
	float value;

	DirectX::XMStoreFloat(&value, temp);

	result.x() = value;

	return result;
#elif defined(KOTEK_USE_MATH_LIBRARY_GLM)
	return (a.Get_Base() / b);
#elif defined(KOTEK_USE_MATH_LIBRARY_OWN)
	return vector1f(a.Get_Base() / b);
#else
	#error unknown math library
#endif
}

KOTEK_END_NAMESPACE_MATH
KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK
