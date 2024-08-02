//!
//! \file   utils/test_types.h
//! \author KanjiMachine
//! \brief  Types used in RTTI serialization unit tests.
//!

namespace km::serialization
{
class archive;
}

namespace km::rtti::serialization
{
using namespace km::serialization;
}

namespace km::rtti::serialization::unit_tests
{

//! \brief Test struct with a valid serialization ID and proxy.
//! \details This type is default-constructible.
struct serializable_struct
{
	int value = 42;

	void serialize(archive& t_archive);
};

//! \brief Test struct without a serialization ID.
struct struct_without_id
{
	int value = 7;

	void serialize(archive& t_archive);
};

//! \brief Test struct with an invalid serialization ID.
struct struct_with_invalid_id
{
	int value = 3;

	void serialize(archive& t_archive);
};

//! \brief Test struct without a serialization proxy.
struct struct_without_proxy
{
	int value = 99;
};

//! \brief Test serializable class with a custom constructor.
//! \details This type is not default-constructible and needs a custom initialization context for serialization.
class non_default_constructible_class
{
public:
	explicit non_default_constructible_class(int t_my_int, float t_my_float, char t_my_char) noexcept;

	void serialize(archive& t_archive);
	int get_my_int() const noexcept;
	void set_my_int(int t_value) noexcept;
	float get_my_float() const noexcept;
	void set_my_float(float t_value) noexcept;
	char get_my_char() const noexcept;
	void set_my_char(char t_value) noexcept;

private:
	int m_my_int;
	float m_my_float;
	char m_my_char;
};

//! \brief Test non-serializable base class.
class non_serializable_base_class
{
public:
	virtual ~non_serializable_base_class() {}

	virtual int get_my_int() const noexcept = 0;
};

//! \brief Test serializable derived class.
class serializable_derived_class : public non_serializable_base_class
{
public:
	serializable_derived_class(int t_my_int = 4) noexcept;

	void serialize(archive& t_archive);

	// non_serializable_base_class
	virtual int get_my_int() const noexcept override;
	// ~non_serializable_base_class

private:
	int m_my_int;
};

//! \brief Test serializable enum type.
enum class serializable_enum
{
	first_value,
	second_value,
	third_value
};

extern int serializable_variable;
extern int variable_without_id;
extern int variable_with_invalid_id;

bool serializable_function(int t_value);
bool function_without_id(int t_value);
bool function_with_invalid_id(int t_value);

}
