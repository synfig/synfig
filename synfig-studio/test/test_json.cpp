/*!	\file test/test_json.cpp
**	\brief Tests for JSON parser
**
**	\legal
**	Copyright (c) 2002-2005 Robert B. Quattlebaum Jr., Adrian Bentley
**	Copyright (c) 2025 Synfig authors
**
**	This file is part of Synfig.
**
**	Synfig is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 2 of the License, or
**	(at your option) any later version.
**
**	Synfig is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with Synfig.  If not, see <https://www.gnu.org/licenses/>.
**	\endlegal
*/

#include <synfigapp/action.h>
#include "test_base.h"
#include <gui/json.h>

void
test_parse_simple_string_value()
{
	auto d = JSON::Parser::parse("\"value\"");
	ASSERT(d.is_string());
	ASSERT_EQUAL("value", d.get_string());
	ASSERT_EQUAL("\"value\"", d.stringify());
}

void
test_parse_empty_string()
{
	auto d = JSON::Parser::parse("\"\"");
	ASSERT(d.is_string());
	ASSERT_EQUAL("", d.get_string());
	ASSERT_EQUAL("\"\"", d.stringify());
}

void
test_parse_number_zero()
{
	auto d = JSON::Parser::parse("0");
	ASSERT(d.is_number());
	ASSERT_EQUAL(0.0, d.get_number());
	ASSERT_EQUAL(0, d.get_int());
	ASSERT_EQUAL("0", d.stringify());
}

void
test_parse_positive_integer_1_digit()
{
	auto d = JSON::Parser::parse("3");
	ASSERT(d.is_number());
	ASSERT_EQUAL(3.0, d.get_number());
	ASSERT_EQUAL(3, d.get_int());
	ASSERT_EQUAL("3", d.stringify());
}

void
test_parse_positive_integer_2_digits()
{
	auto d = JSON::Parser::parse("395");
	ASSERT(d.is_number());
	ASSERT_EQUAL(395.0, d.get_number());
	ASSERT_EQUAL(395, d.get_int());
	ASSERT_EQUAL("395", d.stringify());
}

void
test_parse_negative_integer_1_digit()
{
	auto d = JSON::Parser::parse("-3");
	ASSERT(d.is_number());
	ASSERT_EQUAL(-3.0, d.get_number());
	ASSERT_EQUAL(-3, d.get_int());
	ASSERT_EQUAL("-3", d.stringify());
}

void
test_parse_negative_integer_2_digits()
{
	auto d = JSON::Parser::parse("-395");
	ASSERT(d.is_number());
	ASSERT_EQUAL(-395.0, d.get_number());
	ASSERT_EQUAL(-395, d.get_int());
	ASSERT_EQUAL("-395", d.stringify());
}

void
test_parse_with_leading_zero_is_invalid_for_integers()
{
	ASSERT_EXCEPTION_THROWN(std::invalid_argument, JSON::Parser::parse("05"));
	ASSERT_EXCEPTION_THROWN(std::invalid_argument, JSON::Parser::parse("058"));
	ASSERT_EXCEPTION_THROWN(std::invalid_argument, JSON::Parser::parse("-05"));
	ASSERT_EXCEPTION_THROWN(std::invalid_argument, JSON::Parser::parse("-058"));
}

void
test_parse_empty_object()
{
	auto d = JSON::Parser::parse("{}");
	ASSERT_EQUAL(0, d.size());
}

void
test_parse_simple_object_with_string_value()
{
	auto d = JSON::Parser::parse("{\"key\":\"value\"}");
	ASSERT(d.is_object());
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.has_key("key"));
	ASSERT_EQUAL("value", d.at("key").get_string());
}

void
test_parse_simple_object_with_int_value()
{
	auto d = JSON::Parser::parse("{\"key\":32}");
	ASSERT_EQUAL(1, d.size());
	ASSERT_EQUAL(32, d.at("key").get_int());
}

void
test_parse_simple_object_with_negative_int_value()
{
	auto d = JSON::Parser::parse("{\"key\":-32}");
	ASSERT_EQUAL(1, d.size());
	ASSERT_EQUAL(-32, d.at("key").get_int());
}

void
test_parse_simple_object_with_boolean_value()
{
	auto d = JSON::Parser::parse("{\"key\":true}");
	ASSERT_EQUAL(1, d.size());
	ASSERT_EQUAL(true, d.at("key").get_bool());

	d = JSON::Parser::parse("{\"key\":false}");
	ASSERT_EQUAL(1, d.size());
	ASSERT_EQUAL(false, d.at("key").get_bool());
}

void
test_parse_simple_object_with_null_value()
{
	auto d = JSON::Parser::parse("{\"key\":null}");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("key").is_null());
	ASSERT_EQUAL("null", d.at("key").stringify());
}

void
test_parse_simple_object_with_whitespaces()
{
	auto d = JSON::Parser::parse(" \t\n { \t\n \"key\" \t\n : \t\r null \t\r } \t\t");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("key").is_null());
	ASSERT_EQUAL("null", d.at("key").stringify());
}

void
test_parse_simple_object_with_whitespaces_in_key()
{
	auto d = JSON::Parser::parse("{\"key \":null} \t\t");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("key ").is_null());
	ASSERT_EQUAL("null", d.at("key ").stringify());

	d = JSON::Parser::parse("{\"ke y \":null} \t\t");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("ke y ").is_null());
	ASSERT_EQUAL("null", d.at("ke y ").stringify());

	d = JSON::Parser::parse("{\" ke y \":null} \t\t");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at(" ke y ").is_null());
	ASSERT_EQUAL("null", d.at(" ke y ").stringify());
}

void
test_parse_object_with_two_keys()
{
	auto d = JSON::Parser::parse("{\"key\":\"Hello\",\"door\":\"World\"}");
	ASSERT_EQUAL(2, d.size());
	ASSERT_EQUAL("Hello", d.at("key").get_string());
	ASSERT_EQUAL("World", d.at("door").get_string());
}

void
test_parse_object_with_two_keys_with_whitespaces_between_them()
{
	auto d = JSON::Parser::parse("{\"key\":\"Hello\" \t , \t \"door\":\"World\"}");
	ASSERT_EQUAL(2, d.size());
	ASSERT_EQUAL("Hello", d.at("key").get_string());
	ASSERT_EQUAL("World", d.at("door").get_string());
}

void
test_does_not_parse_object_with_extra_comma()
{
	ASSERT_EXCEPTION_THROWN(std::runtime_error, JSON::Parser::parse("{\"key\":\"Hello\",,\"door\":\"World\"}"));
}

void
test_does_not_parse_object_with_extra_comma_at_end()
{
	ASSERT_EXCEPTION_THROWN(std::runtime_error, JSON::Parser::parse("{\"key\":\"Hello\",\"door\":\"World\",}"));
}

void
test_parse_array_in_object()
{
	auto d = JSON::Parser::parse("{\"key\":[]}");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("key").is_array());
	ASSERT(d.at("key").empty());
	ASSERT_EQUAL(0, d.at("key").size());

	d = JSON::Parser::parse("{\"key\":[1,2,3,4]}");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("key").is_array());
	ASSERT_EQUAL(4, d.at("key").get_array().size());
	ASSERT_EQUAL(4, d.at("key").size());
	ASSERT(d.at("key").get_array()[0].is_number());
	ASSERT(d.at("key").get_array()[0].is_int());
	ASSERT_EQUAL(1, d.at("key").get_array()[0].get_int());
	ASSERT(d.at("key").get_array()[3].is_int());
	ASSERT_EQUAL(4, d.at("key").get_array()[3].get_int());

	d = JSON::Parser::parse("{\"key\": [1, 2,3,\"hi\" , 5.32] }");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("key").is_array());
	ASSERT_EQUAL(5, d.at("key").get_array().size());
	ASSERT_EQUAL(5, d.at("key").size());
	ASSERT(d.at("key").get_array()[0].is_number());
	ASSERT(d.at("key").get_array()[0].is_int());
	ASSERT_EQUAL(1, d.at("key").get_array()[0].get_int());
	ASSERT(d.at("key").get_array()[3].is_string());
	ASSERT_EQUAL("hi", d.at("key").get_array()[3].get_string());
	ASSERT(d.at("key").get_array()[4].is_real());
	ASSERT_EQUAL(5.32, d.at("key").get_array()[4].get_real());

	d = JSON::Parser::parse("{\"key\":[1, 2,3,[]]}");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("key").is_array());
	ASSERT_EQUAL(4, d.at("key").get_array().size());
	ASSERT_EQUAL(4, d.at("key").size());
	ASSERT(d.at("key").get_array()[0].is_number());
	ASSERT(d.at("key").get_array()[0].is_int());
	ASSERT_EQUAL(1, d.at("key").get_array()[0].get_int());
	ASSERT(d.at("key").get_array()[3].is_array());
	ASSERT(d.at("key").get_array()[3].empty());
	ASSERT_EQUAL(0, d.at("key").get_array()[3].get_array().size());

	d = JSON::Parser::parse("{\"key\":[1, 2,3,[\"a\", false], -58]}");
	ASSERT_EQUAL(1, d.size());
	ASSERT(d.at("key").is_array());
	ASSERT_EQUAL(5, d.at("key").get_array().size());
	ASSERT_EQUAL(5, d.at("key").size());
	ASSERT(d.at("key").get_array()[0].is_number());
	ASSERT(d.at("key").get_array()[0].is_int());
	ASSERT_EQUAL(1, d.at("key").get_array()[0].get_int());
	ASSERT(d.at("key").get_array()[3].is_array());
	ASSERT_EQUAL(2, d.at("key").get_array()[3].get_array().size());
	ASSERT(d.at("key").get_array()[3].get_array()[1].is_bool());
	ASSERT_EQUAL(false, d.at("key").get_array()[3].get_array()[1].get_bool());
	ASSERT(d.at("key").get_array()[4].is_int());
	ASSERT_EQUAL(-58, d.at("key").get_array()[4].get_int());
}

// void
// test_ignore_nested_object()
// {
// 	auto d = JSON::Parser::parse("{\"key\":{}}");
// 	ASSERT_EQUAL(1, d.size());
// 	ASSERT_EQUAL("", d.at("key"));

// 	d = JSON::Parser::parse("{\"key\":{\"inner\":\"value\"}}");
// 	ASSERT_EQUAL(1, d.size());
// 	ASSERT_EQUAL("", d.at("key"));

// 	d = JSON::Parser::parse("{\"key\":{\"inner\":[]}}");
// 	ASSERT_EQUAL(1, d.size());
// 	ASSERT_EQUAL("", d.at("key"));

// 	d = JSON::Parser::parse("{\"key\":{\"inner\":{\"even more inner\":\"value\"}}}");
// 	ASSERT_EQUAL(1, d.size());
// 	ASSERT_EQUAL("", d.at("key"));
// }

void
test_parse_simple_string()
{
	auto d = JSON::Parser::parse("{\"key\":\"Hello, World\"}");
	ASSERT_EQUAL("Hello, World", d.at("key").get_string());
}

void
test_parse_string_basic_backslash_escape()
{
	auto d = JSON::Parser::parse("{\"key\":\"Hello, \\\"World\\\"\"}");
	ASSERT_EQUAL("Hello, \"World\"", d.at("key").get_string());

	d = JSON::Parser::parse("{\"key\":\"Testing\\\"\\\\\\/\\b\\f\\n\\r\\t\"}");
	ASSERT_EQUAL("Testing\"\\/\b\f\n\r\t", d.at("key").get_string());
}

void
test_parse_string_basic_backslash_escape_at_the_beginning_of_string()
{
	auto d = JSON::Parser::parse("{\"key\":\"\\\"\\\\\\/\\b\\f\\n\\r\\t\"}");
	ASSERT_EQUAL("\"\\/\b\f\n\r\t", d.at("key").get_string());
}

void
test_parse_string_incomplete_basic_backslash_escape()
{
	ASSERT_EXCEPTION_THROWN(std::runtime_error, JSON::Parser::parse("{\"key\":\"Incomplete\\\"}"));
}

void
test_parse_string_inexistent_basic_backslash_escape()
{
	auto d = JSON::Parser::parse("{\"key\":\"In\\existent\"}");
	ASSERT_EQUAL(u8"In�xistent", d.at("key").get_string());
}

void
test_parse_string_unicode_escape_simple()
{
	auto d = JSON::Parser::parse("{\"key\":\"\\u0031\"}");
	ASSERT_EQUAL("1", d.at("key").get_string());

	d = JSON::Parser::parse("{\"key\":\"A\\u0031-\"}");
	ASSERT_EQUAL("A1-", d.at("key").get_string());
}

void
test_parse_string_incomplete_unicode_escape()
{
	auto d = JSON::Parser::parse("{\"key\":\"\\u00b\"}");
	ASSERT_EQUAL(u8"�", d.at("key").get_string());
}

void
test_parse_string_incomplete_unicode_escape_continues_parsing_from_last_valid_hex_char()
{
	auto d = JSON::Parser::parse("{\"key\":\"\\u00b Here\"}");
	ASSERT_EQUAL("� Here", d.at("key").get_string());

	d = JSON::Parser::parse("{\"key\":\"\\u00b\\u0030\"}");
	ASSERT_EQUAL("�0", d.at("key").get_string());
}

void
test_parse_string_unicode_escape()
{
	auto d = JSON::Parser::parse("{\"key\":\"\\u64\"}");
	ASSERT_EQUAL(u8"d", d.at("key").get_string());
}

void
test_parse_string_unicode_escape_utf8_two_bytes()
{
	auto d = JSON::Parser::parse("{\"key\":\"\\u061f\"}");
	ASSERT_EQUAL(u8"؟", d.at("key").get_string());
}

void
test_parse_string_unicode_escape_utf8_three_bytes()
{
	auto d = JSON::Parser::parse("{\"key\":\"\\u27f5\"}");
	ASSERT_EQUAL(u8"⟵", d.at("key").get_string());
}

void
test_parse_string_non_bmp_unicode_escape()
{
	auto d = JSON::Parser::parse("{\"key\":\"\\ud83d\\ude00\"}");
	ASSERT_EQUAL(u8"😀", d.at("key").get_string()); // U+1F600 -> f0 9f 98 80
}

void
test_stringify_string_value()
{
	ASSERT_EQUAL("\"simple\"", JSON::stringify("simple"));
}

void
test_stringify_quotable_string_value()
{
	ASSERT_EQUAL("\"not that \\\"simple\\\"\"", JSON::stringify("not that \"simple\""));
}

void
test_stringify_int_value()
{
	ASSERT_EQUAL("3", JSON::stringify(3));
	ASSERT_EQUAL("34", JSON::stringify(34));
}

void
test_stringify_negative_int_value()
{
	ASSERT_EQUAL("-3", JSON::stringify(-3));
	ASSERT_EQUAL("-43", JSON::stringify(-43));
}

void
test_stringify_real_value()
{
	ASSERT_EQUAL("3.255", JSON::stringify(3.255));
	ASSERT_EQUAL("-43.12", JSON::stringify(-43.12));
}

void
test_stringify_real_value_with_exponential_notation()
{
	ASSERT_EQUAL("1.2e+23", JSON::stringify(1.2e+23));
}

void
test_stringify_boolean_value()
{
	ASSERT_EQUAL("true", JSON::stringify(true));
	ASSERT_EQUAL("false", JSON::stringify(false));
}

void
test_stringify_null_value()
{
	ASSERT_EQUAL("null", JSON::stringify(nullptr));
}

void
test_stringify_empty_object()
{
	ASSERT_EQUAL("{}", JSON::stringify(std::map<std::string, std::string>{}));
}

void
test_stringify_simple_object()
{
	ASSERT_EQUAL("{\"key\":\"value\"}", JSON::stringify(std::map<std::string, std::string>{{"key", "value"}}));
}

void
test_stringify_object_with_two_keys()
{
	ASSERT_EQUAL("{\"key1\":\"value1\",\"key2\":\"value2\"}", JSON::stringify(std::map<std::string, std::string>{{"key1", "value1"},{"key2", "value2"}}));
}

void
test_stringify_empty_array()
{
	ASSERT_EQUAL("[]", JSON::stringify(std::vector<std::string>{}));
}

void
test_stringify_simple_array()
{
	ASSERT_EQUAL("[\"value\"]", JSON::stringify(std::vector<std::string>{"value"}));
}

void
test_stringify_array_with_two_items()
{
	ASSERT_EQUAL("[\"value1\",\"value2\"]", JSON::stringify(std::vector<std::string>{"value1", "value2"}));
}

int main(int argc, const char* argv[])
{
	TEST_SUITE_BEGIN();

	TEST_FUNCTION(test_parse_simple_string_value);
	TEST_FUNCTION(test_parse_empty_string);

	TEST_FUNCTION(test_parse_number_zero);
	TEST_FUNCTION(test_parse_positive_integer_1_digit);
	TEST_FUNCTION(test_parse_positive_integer_2_digits);
	TEST_FUNCTION(test_parse_negative_integer_1_digit);
	TEST_FUNCTION(test_parse_negative_integer_2_digits);
	TEST_FUNCTION(test_parse_with_leading_zero_is_invalid_for_integers);

	TEST_FUNCTION(test_parse_empty_object);
	TEST_FUNCTION(test_parse_simple_object_with_string_value);
	TEST_FUNCTION(test_parse_simple_object_with_int_value);
	TEST_FUNCTION(test_parse_simple_object_with_negative_int_value);
	TEST_FUNCTION(test_parse_simple_object_with_boolean_value);
	TEST_FUNCTION(test_parse_simple_object_with_null_value);
	TEST_FUNCTION(test_parse_simple_object_with_string_value);
	TEST_FUNCTION(test_parse_simple_object_with_whitespaces);
	TEST_FUNCTION(test_parse_simple_object_with_whitespaces_in_key);
	TEST_FUNCTION(test_parse_object_with_two_keys);
	TEST_FUNCTION(test_parse_object_with_two_keys_with_whitespaces_between_them);
	TEST_FUNCTION(test_does_not_parse_object_with_extra_comma);
	TEST_FUNCTION(test_does_not_parse_object_with_extra_comma_at_end);

	TEST_FUNCTION(test_parse_array_in_object);
	// TEST_FUNCTION(test_ignore_nested_object);

	TEST_FUNCTION(test_parse_simple_string);
	TEST_FUNCTION(test_parse_string_basic_backslash_escape);
	TEST_FUNCTION(test_parse_string_basic_backslash_escape_at_the_beginning_of_string);
	TEST_FUNCTION(test_parse_string_incomplete_basic_backslash_escape);
	TEST_FUNCTION(test_parse_string_inexistent_basic_backslash_escape);
	TEST_FUNCTION(test_parse_string_unicode_escape_simple);
	TEST_FUNCTION(test_parse_string_incomplete_unicode_escape);
	TEST_FUNCTION(test_parse_string_incomplete_unicode_escape_continues_parsing_from_last_valid_hex_char);
	TEST_FUNCTION(test_parse_string_unicode_escape_utf8_two_bytes);
	TEST_FUNCTION(test_parse_string_unicode_escape_utf8_three_bytes);
	TEST_FUNCTION(test_parse_string_non_bmp_unicode_escape);

	TEST_FUNCTION(test_stringify_string_value);
	TEST_FUNCTION(test_stringify_quotable_string_value);
	TEST_FUNCTION(test_stringify_int_value);
	TEST_FUNCTION(test_stringify_negative_int_value);
	TEST_FUNCTION(test_stringify_real_value);
	TEST_FUNCTION(test_stringify_real_value_with_exponential_notation);
	TEST_FUNCTION(test_stringify_boolean_value);
	TEST_FUNCTION(test_stringify_null_value);
	TEST_FUNCTION(test_stringify_empty_object);
	TEST_FUNCTION(test_stringify_simple_object);
	TEST_FUNCTION(test_stringify_object_with_two_keys);
	TEST_FUNCTION(test_stringify_empty_array);
	TEST_FUNCTION(test_stringify_simple_array);
	TEST_FUNCTION(test_stringify_array_with_two_items);

	TEST_SUITE_END();

	return tst_exit_status;
}
