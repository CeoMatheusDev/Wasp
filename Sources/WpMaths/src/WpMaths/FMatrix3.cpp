/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cmath>
#include <cstring>
#include <stdexcept>
#include <string>

#include "WpMaths/FMatrix3.h"

const WpMaths::FMatrix3 WpMaths::FMatrix3::Identity = WpMaths::FMatrix3(1.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 1.0f);

WpMaths::FMatrix3::FMatrix3() : FMatrix3(
	1.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 1.0f
)
{
}

WpMaths::FMatrix3::FMatrix3(float p_value)
{
	for (float& element : data)
		element = p_value;
}

WpMaths::FMatrix3::FMatrix3(float p_element1, float p_element2, float p_element3, float p_element4, float p_element5, float p_element6, float p_element7, float p_element8, float p_element9)
{
	data[0] = p_element1;
	data[1] = p_element2;
	data[2] = p_element3;
	data[3] = p_element4;
	data[4] = p_element5;
	data[5] = p_element6;
	data[6] = p_element7;
	data[7] = p_element8;
	data[8] = p_element9;
}

WpMaths::FMatrix3::FMatrix3(const WpMaths::FMatrix3& p_other)
{
	*this = p_other;
}

WpMaths::FMatrix3& WpMaths::FMatrix3::operator=(const WpMaths::FMatrix3& p_other)
{
	memcpy(this->data, p_other.data, 9 * sizeof(float));
	return *this;
}

bool WpMaths::FMatrix3::operator==(const WpMaths::FMatrix3& p_other)
{
	return AreEquals(*this, p_other);
}

WpMaths::FMatrix3 WpMaths::FMatrix3::operator+(const WpMaths::FMatrix3& p_other) const
{
	return Add(*this, p_other);
}

WpMaths::FMatrix3& WpMaths::FMatrix3::operator+=(const WpMaths::FMatrix3& p_other)
{
	*this = Add(*this, p_other);
	return *this;
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::operator-(const WpMaths::FMatrix3& p_other) const
{
	return Subtract(*this, p_other);
}

WpMaths::FMatrix3& WpMaths::FMatrix3::operator-=(const WpMaths::FMatrix3& p_other)
{
	*this = Subtract(*this, p_other);
	return *this;
}

WpMaths::FMatrix3 WpMaths::FMatrix3::operator*(float p_scalar) const
{
	return Multiply(*this, p_scalar);
}

WpMaths::FMatrix3& WpMaths::FMatrix3::operator*=(float p_scalar)
{
	*this = Multiply(*this, p_scalar);
	return *this;
}

WpMaths::FVector3 WpMaths::FMatrix3::operator*(const FVector3& p_vector) const
{
	return Multiply(*this, p_vector);
}

WpMaths::FMatrix3 WpMaths::FMatrix3::operator*(const WpMaths::FMatrix3& p_other) const
{
	return Multiply(*this, p_other);
}

WpMaths::FMatrix3& WpMaths::FMatrix3::operator*=(const WpMaths::FMatrix3& p_other)
{
	*this = Multiply(*this, p_other);
	return *this;
}

WpMaths::FMatrix3 WpMaths::FMatrix3::operator/(float p_scalar) const
{
	return Divide(*this, p_scalar);
}

WpMaths::FMatrix3& WpMaths::FMatrix3::operator/=(float p_scalar)
{
	*this = Divide(*this, p_scalar);
	return *this;
}

WpMaths::FMatrix3 WpMaths::FMatrix3::operator/(const WpMaths::FMatrix3& p_other) const
{
	return Divide(*this, p_other);
}

WpMaths::FMatrix3& WpMaths::FMatrix3::operator/=(const WpMaths::FMatrix3& p_other)
{
	*this = Divide(*this, p_other);
	return *this;
}

float& WpMaths::FMatrix3::operator()(uint8_t p_row, uint8_t p_column)
{
	if (p_row >= 3 || p_column >= 3)
		throw std::out_of_range(
			"Invalid index : " + std::to_string(p_row) + "," + std::to_string(p_column) + " is out of range");
	return data[3 * p_row + p_column];
}

bool WpMaths::FMatrix3::AreEquals(const WpMaths::FMatrix3& p_left, const WpMaths::FMatrix3& p_right)
{
	return memcmp(&p_left, &p_right, 9 * sizeof(float)) == 0;
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Add(const WpMaths::FMatrix3 & p_left, float p_scalar)
{
	FMatrix3 result(p_left);
	for (uint8_t i = 0; i < 9; ++i)
		result.data[i] += p_scalar;
	return result;
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Add(const WpMaths::FMatrix3& p_left, const WpMaths::FMatrix3 & p_right)
{
	FMatrix3 result(p_left);
	for (uint8_t i = 0; i < 9; ++i)
		result.data[i] += p_right.data[i];
	return result;
}

WpMaths::FMatrix3 WpMaths::FMatrix3::Subtract(const WpMaths::FMatrix3& p_left, float p_scalar)
{
	FMatrix3 result(p_left);
	for (float& element : result.data)
	{
		element -= p_scalar;
	}
	return result;
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Subtract(const WpMaths::FMatrix3& p_left, const WpMaths::FMatrix3& p_right)
{
	FMatrix3 result(p_left);
	for (uint8_t i = 0; i < 9; ++i)
		result.data[i] -= p_right.data[i];
	return result;
}

WpMaths::FMatrix3 WpMaths::FMatrix3::Multiply(const WpMaths::FMatrix3& p_left, float p_scalar)
{
	FMatrix3 result(p_left);
	for (float& element : result.data)
	{
		element *= p_scalar;
	}
	return result;
}

WpMaths::FVector3 WpMaths::FMatrix3::Multiply(const WpMaths::FMatrix3& p_matrix, const FVector3& p_vector)
{
	FVector3 result;
	result.x = ((p_matrix.data[0] * p_vector.x) + (p_matrix.data[1] * p_vector.y) + (p_matrix.data[2] *
		p_vector.z));
	result.y = ((p_matrix.data[3] * p_vector.x) + (p_matrix.data[4] * p_vector.y) + (p_matrix.data[5] *
		p_vector.z));
	result.z = ((p_matrix.data[6] * p_vector.x) + (p_matrix.data[7] * p_vector.y) + (p_matrix.data[8] *
		p_vector.z));

	return result;
}

WpMaths::FMatrix3 WpMaths::FMatrix3::Multiply(const WpMaths::FMatrix3& p_left, const WpMaths::FMatrix3& p_right)
{
	return FMatrix3(
		(p_left.data[0] * p_right.data[0]) + (p_left.data[1] * p_right.data[3]) + (p_left.data[2
		] * p_right.data[6]),
		(p_left.data[0] * p_right.data[1]) + (p_left.data[1] * p_right.data[4]) + (p_left.data[2
		] * p_right.data[7]),
		(p_left.data[0] * p_right.data[2]) + (p_left.data[1] * p_right.data[5]) + (p_left.data[2
		] * p_right.data[8]),

		(p_left.data[3] * p_right.data[0]) + (p_left.data[4] * p_right.data[3]) + (p_left.data[5
		] * p_right.data[6]),
		(p_left.data[3] * p_right.data[1]) + (p_left.data[4] * p_right.data[4]) + (p_left.data[5
		] * p_right.data[7]),
		(p_left.data[3] * p_right.data[2]) + (p_left.data[4] * p_right.data[5]) + (p_left.data[5
		] * p_right.data[8]),

		(p_left.data[6] * p_right.data[0]) + (p_left.data[7] * p_right.data[3]) + (p_left.data[8
		] * p_right.data[6]),
		(p_left.data[6] * p_right.data[1]) + (p_left.data[7] * p_right.data[4]) + (p_left.data[8
		] * p_right.data[7]),
		(p_left.data[6] * p_right.data[2]) + (p_left.data[7] * p_right.data[5]) + (p_left.data[8
		] * p_right.data[8]));
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Divide(const WpMaths::FMatrix3& p_left, float p_scalar)
{
	FMatrix3 result(p_left);
	for (float& element : result.data)
	{
		element /= p_scalar;
	}
	return result;
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Divide(const WpMaths::FMatrix3& p_left, const WpMaths::FMatrix3 & p_right)
{
	return p_left * Inverse(p_right);
}

bool WpMaths::FMatrix3::IsIdentity(const WpMaths::FMatrix3& p_matrix)
{ 
	return memcmp(Identity.data, p_matrix.data, 9 * sizeof(float)) == 0;
}

float WpMaths::FMatrix3::Determinant(const WpMaths::FMatrix3& p_matrix)
{
	return p_matrix.data[0] * (p_matrix.data[4] * p_matrix.data[8] - p_matrix.data[5] * p_matrix.data[7])
		- p_matrix.data[3] * (p_matrix.data[1] * p_matrix.data[8] - p_matrix.data[2] * p_matrix.data[7])
		+ p_matrix.data[6] * (p_matrix.data[1] * p_matrix.data[5] - p_matrix.data[2] * p_matrix.data[4]);
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Transpose(const WpMaths::FMatrix3& p_matrix)
{
	FMatrix3 result;

	result.data[0] = p_matrix.data[0];
	result.data[1] = p_matrix.data[3];
	result.data[2] = p_matrix.data[6];

	result.data[3] = p_matrix.data[1];
	result.data[4] = p_matrix.data[4];
	result.data[5] = p_matrix.data[7];

	result.data[6] = p_matrix.data[2];
	result.data[7] = p_matrix.data[5];
	result.data[8] = p_matrix.data[8];

	return result;
} 

WpMaths::FMatrix3 WpMaths ::FMatrix3::Cofactor(const WpMaths::FMatrix3& p_matrix)
{
	return FMatrix3(
		((p_matrix.data[4] * p_matrix.data[8]) - (p_matrix.data[5] * p_matrix.data[7])), //0
		-((p_matrix.data[3] * p_matrix.data[8]) - (p_matrix.data[5] * p_matrix.data[6])), //1
		((p_matrix.data[3] * p_matrix.data[7]) - (p_matrix.data[4] * p_matrix.data[6])), //2
		-((p_matrix.data[1] * p_matrix.data[8]) - (p_matrix.data[2] * p_matrix.data[7])), //3
		((p_matrix.data[0] * p_matrix.data[8]) - (p_matrix.data[2] * p_matrix.data[6])), //4
		-((p_matrix.data[0] * p_matrix.data[7]) - (p_matrix.data[1] * p_matrix.data[6])), //5
		((p_matrix.data[1] * p_matrix.data[5]) - (p_matrix.data[2] * p_matrix.data[4])), //6
		-((p_matrix.data[0] * p_matrix.data[5]) - (p_matrix.data[2] * p_matrix.data[3])), //7 
		((p_matrix.data[0] * p_matrix.data[4]) - (p_matrix.data[1] * p_matrix.data[3]))); //8
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Minor(const WpMaths::FMatrix3& p_matrix)
{
	return FMatrix3(
		((p_matrix.data[4] * p_matrix.data[8]) - (p_matrix.data[5] * p_matrix.data[7])), //0
		((p_matrix.data[3] * p_matrix.data[8]) - (p_matrix.data[5] * p_matrix.data[6])), //1
		((p_matrix.data[3] * p_matrix.data[7]) - (p_matrix.data[4] * p_matrix.data[6])), //2
		((p_matrix.data[1] * p_matrix.data[8]) - (p_matrix.data[2] * p_matrix.data[7])), //3
		((p_matrix.data[0] * p_matrix.data[8]) - (p_matrix.data[2] * p_matrix.data[6])), //4
		((p_matrix.data[0] * p_matrix.data[7]) - (p_matrix.data[1] * p_matrix.data[6])), //5
		((p_matrix.data[1] * p_matrix.data[5]) - (p_matrix.data[2] * p_matrix.data[4])), //6
		((p_matrix.data[0] * p_matrix.data[5]) - (p_matrix.data[2] * p_matrix.data[3])), //7 
		((p_matrix.data[0] * p_matrix.data[4]) - (p_matrix.data[1] * p_matrix.data[3]))); //8
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Adjoint(const WpMaths::FMatrix3& p_other)
{
	return Transpose(Cofactor(p_other));
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Inverse(const WpMaths::FMatrix3& p_matrix)
{
	const float determinant = Determinant(p_matrix);
	if (determinant == 0)
		throw std::logic_error("Division by 0");

	return Adjoint(p_matrix) / determinant;
}

WpMaths::FMatrix3 WpMaths::FMatrix3::Translation(const FVector2& p_translation)
{
	return FMatrix3(1, 0, p_translation.x,
					0, 1, p_translation.y,
					0, 0, 1);
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Translate(const WpMaths::FMatrix3& p_matrix, const FVector2& p_translation)
{
	return p_matrix * Translation(p_translation);
}

WpMaths::FMatrix3 WpMaths::FMatrix3::Rotation(float p_rotation)
{
	return FMatrix3(std::cos(p_rotation), -std::sin(p_rotation), 0,
					std::sin(p_rotation), std::cos(p_rotation), 0,
					0, 0, 1);
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Rotate(const WpMaths::FMatrix3& p_matrix, float p_rotation)
{
	return p_matrix * Rotation(p_rotation);
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Scaling(const FVector2 & p_scale)
{
	return FMatrix3(p_scale.x, 0, 0,
					0, p_scale.y, 0,
					0, 0, 1);
}

WpMaths::FMatrix3 WpMaths ::FMatrix3::Scale(const WpMaths::FMatrix3 & p_matrix, const FVector2 & p_scale)
{
	return p_matrix * Scaling(p_scale);
}

WpMaths::FVector3 WpMaths::FMatrix3::GetRow(const FMatrix3& p_matrix, uint8_t p_row) 
{
	if (p_row >= 3)
		throw std::out_of_range("Invalid index : " + std::to_string(p_row) + " is out of range");

	return FVector3(p_matrix.data[p_row * 3], p_matrix.data[p_row * 3 + 1], p_matrix.data[p_row * 3 + 2]);
}

WpMaths::FVector3 WpMaths::FMatrix3::GetColumn(const FMatrix3& p_matrix, uint8_t p_column)
{
	if (p_column >= 3)
		throw std::out_of_range("Invalid index : " + std::to_string(p_column) + " is out of range");

	return FVector3(p_matrix.data[p_column + 6], p_matrix.data[p_column + 3], p_matrix.data[p_column]);
}
