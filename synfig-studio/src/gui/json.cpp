/* === S Y N F I G ========================================================= */
/*!	\file gui/json.cpp
**	\brief JSON parser and writer
**
**	\legal
**	Copyright (c) 2023-2025 Synfig Contributors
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
/* ========================================================================= */

/* === H E A D E R S ======================================================= */

#ifdef USING_PCH
#	include "pch.h"
#else
#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif

#include "json.h"

#include <sstream>
#include <stdexcept>

#include <synfig/filesystemnative.h>
#include <synfig/general.h>
#include <synfig/localization.h>

#endif

/* === U S I N G =========================================================== */

using namespace JSON;

typedef std::string String; // for calling std::string::~string() in old OSX

/* === M A C R O S ========================================================= */

/* === G L O B A L S ======================================================= */

/* === P R O C E D U R E S ================================================= */

static char
decode_hexadecimal(char c)
{
	if (c >= '0' && c <= '9') {
		return c - '0';
	} else if (c >= 'a' && c <= 'f') {
		return 10 + c - 'a';
	} else if (c >= 'A' && c <= 'F') {
		return 10 + c - 'A';
	}
	return -1;
}

static bool
decode_hexstring_to_codepoint(const char* input, size_t pos, uint16_t& codepoint)
{
	codepoint = 0;
	bool valid_codepoint = true;

	for (int i = 0; i < 4; ++i) {
		char c = input[pos + i];
		codepoint <<= 4;
		if (c >= '0' && c <= '9') {
			codepoint |= c - '0';
		} else if (c >= 'a' && c <= 'f') {
			codepoint |= 10 + (c - 'a');
		} else if (c >= 'A' && c <= 'F') {
			codepoint |= 10 + (c - 'A');
		} else {
			valid_codepoint = false;
			break;
		}
	}
	return valid_codepoint;
}

static void
codepoint_to_utf8(uint32_t codepoint, std::string& utf8)
{
	// check for invalid codepoints
	if (codepoint >= 0xE000 && codepoint < 0xF900) {
		utf8 += u8"�";
		synfig::error("JSON: malformed string: invalid UTF-8 character (private use area)");
		return;
	} else if (codepoint >= 0xF0000 && codepoint < 0xFFFFE) {
		utf8 += u8"�";
		synfig::error("JSON: malformed string: invalid UTF-8 character (supplementary private use area - A)");
		return;
	} else if (codepoint >= 0x100000 && codepoint < 0x10FFFE) {
		utf8 += u8"�";
		synfig::error("JSON: malformed string: invalid UTF-8 character (supplementary private use area - B)");
		return;
	} else if (codepoint >= 0xD800 && codepoint < 0xE000) {
		utf8 += u8"�";
		synfig::error("JSON: malformed string: invalid UTF-8 character (surrogates)");
		return;
	}

	// codepoint to UTF-8
	if (codepoint < 0x0080) {
		utf8 += codepoint & 0x7F;
	} else if (codepoint < 0x0800) {
		utf8 += 0xC0 | (codepoint >> 6);
		utf8 += 0x80 | (codepoint & 0x3F);
	} else if (codepoint < 0xE000) {
		utf8 += 0xE0 | (codepoint >> 12);
		utf8 += 0x80 | ((codepoint & 0x0FC0) >> 6);
		utf8 += 0x80 | (codepoint & 0x3F);
	} else if (codepoint < 0x10000) {
		utf8 += 0xE0 | (codepoint >> 12);
		utf8 += 0x80 | ((codepoint & 0x0FC0) >> 6);
		utf8 += 0x80 | (codepoint & 0x3F);
	} else {
		utf8 += 0xF0 | ((codepoint >> 18) & 0x07);
		utf8 += 0x80 | ((codepoint >> 12) & 0x3F);
		utf8 += 0x80 | ((codepoint >>  6) & 0x3F);
		utf8 += 0x80 | ((codepoint >>  0) & 0x3F);
	}
}

static const char*
get_type_name(const JSON::Value::Type type)
{
	static const std::map<JSON::Value::Type, const char*> type_names =
	{
		{Value::Type::ARRAY, "array"},
		{Value::Type::BOOL, "bool"},
		{Value::Type::INT, "number"},
		{Value::Type::REAL, "number"},
		{Value::Type::NIL, "null"},
		{Value::Type::OBJECT, "object"},
		{Value::Type::STRING, "string"},
	};
	return type_names.at(type);
}

/* === M E T H O D S ======================================================= */

void
Parser::skip_whitespace()
{
	while (pos_ < end_pos_ && (
			input_[pos_] == ' ' || input_[pos_] == '\n' ||
			input_[pos_] == '\r' || input_[pos_] == '\t')
		   ) {
		pos_++;
	}
}

std::string
Parser::parse_string()
{
	pos_++; // Skip opening quote
	std::string value;
	while (pos_ < end_pos_ && input_[pos_] != '"') {
		if (input_[pos_] != '\\') {
			value += input_[pos_];
		} else {
			pos_++;
			if (pos_ >= end_pos_) {
				value += u8"�";
				synfig::error("JSON: malformed string: incomplete escape sequence");
				break;
			}
			switch (input_[pos_]) {
			case '"': value += '"'; break;
			case '\\': value += '\\'; break;
			case '/': value += '/'; break;
			case 'b': value += '\b'; break;
			case 'f': value += '\f'; break;
			case 'n': value += '\n'; break;
			case 'r': value += '\r'; break;
			case 't': value += '\t'; break;
			case 'u': {
				// unicode escape: \u____ (codepoint in hexadecimal)
				uint32_t codepoint = 0;

				if (pos_ + 4 >= end_pos_) {
					value += u8"�";
					pos_ += 4;
					synfig::error("JSON: malformed string: incomplete unicode escape sequence");
					break;
				}

				uint16_t codepoint1 = 0;
				bool valid_codepoint = decode_hexstring_to_codepoint(input_, pos_ + 1, codepoint1);
				if (!valid_codepoint) {
					while (decode_hexadecimal(input_[pos_+1]) != -1)
						++pos_;
					value += u8"�";
					synfig::error("JSON: malformed string: invalid/incomplete unicode escape sequence");
					break;
				}
				pos_ += 4;

				if (codepoint1 < 0xD800 || codepoint1 >= 0xE000) {
					codepoint = codepoint1;
				} else if (codepoint1 >= 0xDC00){
					// UTF-16 low surrogate without previous hight surrogate
					value += u8"�";
					synfig::error("JSON: malformed string: invalid unicode escape sequence for non BMP character: low surrogate only");
					break;
				} else {
					// found UTF-16 high surrogate

					if (pos_ + 1 + 2 + 4 >= end_pos_) { // additional \uXXXX
						value += u8"�";
						synfig::error("JSON: malformed string: incomplete unicode escape sequence for non BMP character");
						break;
					}

					// checking for low surrogate
					if (input_[pos_ + 1] != '\\' && input_[pos_ + 2] != 'u') {
						value += u8"�";
						synfig::error("JSON: malformed string: invalid unicode escape sequence for non BMP character: high surrogate only");
						break;
					}
					pos_ += 2;
					uint16_t codepoint2 = 0;
					bool valid_codepoint2 = decode_hexstring_to_codepoint(input_, pos_ + 1, codepoint2);
					if (!valid_codepoint2) {
						while (decode_hexadecimal(input_[pos_+1]) != -1)
							++pos_;
						synfig::error("JSON: malformed string: incomplete unicode escape sequence: missing low surrogate");
						break;
					}
					if (codepoint2 < 0xDC00 || codepoint2 > 0xDFFF) {
						value += u8"�";
						synfig::error("JSON: malformed string: invalid unicode escape sequence for non BMP character: no low surrogate");
						break;
					}

					codepoint = codepoint1 & 0x03FF;
					codepoint <<= 10;
					codepoint |= codepoint2 & 0x03FF;
					codepoint |= 0x10000;
					pos_ += 4;
				}

				codepoint_to_utf8(codepoint, value);
				break;
			}
			default: {
				value += u8"�";
				synfig::error("JSON: malformed string: unknown escape sequence");
				break;
			}
			}
		}
		pos_++;
	}
	if (pos_ < end_pos_) {
		pos_++; // Skip closing quote
	} else {
		synfig::error("JSON: malformed string: string must end with a closing quote \"");
	}
	return value;
}

Object
Parser::parse_object()
{
	pos_++; // Skip opening brace
	Object object;

	while (true) {
		skip_whitespace();
		if (pos_ >= end_pos_) {
			throw std::runtime_error("JSON: unfinished object: missing closing brace");
		}

		if (input_[pos_] == '}') {
			pos_++;
			break;
		}

		if (!object.empty()) {
			if (input_[pos_] != ',')
				throw std::runtime_error("JSON: Expected comma in object");
			pos_++;
			skip_whitespace();
			if (pos_ >= end_pos_) {
				throw std::runtime_error("JSON: malformed object: missing next key-value pair");
			}
		}

		if (input_[pos_] != '"')
			throw std::runtime_error("JSON: Expected string key in object");

		const std::string key = parse_string();
		if (pos_ >= end_pos_ || key.empty()) {
			throw std::runtime_error("JSON: malformed object: missing key string");
		}
		skip_whitespace();
		if (pos_ >= end_pos_ || input_[pos_] != ':')
			throw std::runtime_error(synfig::strprintf("JSON: Expected colon after key in object (key: %s)", key.c_str()));

		pos_++; // Skip colon

		skip_whitespace();
		if (pos_ >= end_pos_)
			throw std::runtime_error("JSON: missing value for key in object");

		object[key] = parse_value();

		/*
		if (input_[pos_] == '"') {
			object[key] = parse_string();
			if (pos_ >= end_pos_)
				throw std::runtime_error("JSON: incomplete string value in object");
		} else if (input_[pos_] == '{') {
			// Skip nested objects for now, treat as empty string
			int depth = 1;
			while (depth > 0) {
				pos_++;
				if (pos_ >= end_pos_)
					throw std::runtime_error("JSON: malformed object");

				if (input_[pos_] == '{') depth++;
				if (input_[pos_] == '}') depth--;
			}
			pos_++;
			if (pos_ >= end_pos_)
				throw std::runtime_error("JSON: malformed object");
			object[key] = "";
		} else if (input_[pos_] == '[') {
			// Skip arrays for now, treat as empty string
			int depth = 1;
			while (depth > 0) {
				pos_++;
				if (pos_ >= end_pos_)
					throw std::runtime_error("JSON: malformed array");

				if (input_[pos_] == '[') depth++;
				if (input_[pos_] == ']') depth--;
			}
			pos_++;
			if (pos_ >= end_pos_)
				throw std::runtime_error("JSON: malformed object");
			object[key] = "";
		} else {
			// Parse number or other value until next delimiter
			std::string value;
			while (pos_ < end_pos_ && input_[pos_] != ',' && input_[pos_] != '}') {
				value += input_[pos_];
				pos_++;
			}
			object[key] = synfig::right_trim(value);
		}*/
	}

	return object;
}

Array
Parser::parse_array()
{
	Array array;
	pos_++; // skip open bracket [

	while (true) {
		skip_whitespace();
		if (pos_ >= end_pos_) {
			throw std::runtime_error("JSON: unfinished array: missing closing brace");
		}

		if (input_[pos_] == ']') {
			pos_++;
			break;
		}

		if (!array.empty()) {
			if (input_[pos_] != ',')
				throw std::runtime_error("JSON: Expected comma in array");
			pos_++; // skip comma
			skip_whitespace();
			if (pos_ >= end_pos_)
				throw std::runtime_error("JSON: malformed array: missing next element");
		}
		array.push_back(parse_value());
	}
	return array;
}

std::string
Parser::fetch_keyword()
{
	std::string keyword;
	while (pos_ < end_pos_ && ((input_[pos_] >= 'a' && input_[pos_] <= 'z') || (input_[pos_] >= 'A' && input_[pos_] <= 'Z'))) {
		keyword.push_back(input_[pos_]);
		pos_++;
	}
	return keyword;
}

Value
Parser::parse_value()
{
	skip_whitespace();
	if (pos_ >= end_pos_)
		throw std::runtime_error("JSON: unfinished json: expected some value");

	const char next_char = input_[pos_];
	if (next_char == '{')
		return parse_object();
	if (next_char == '[')
		return parse_array();
	if (next_char == '"')
		return parse_string();
	if (next_char == '-' || (next_char >= '0' && next_char <= '9')) {
		// parse number
		// [-]?[1-9][0-9]*[.][0-9]*([eE][+-]?[0-9]*)?
		const bool negative = next_char == '-';
		if (negative) {
			pos_++; // skip minus signal
			if (pos_ >= end_pos_ || !std::isdigit(input_[pos_])) {
				throw std::invalid_argument("JSON: unfinished negative number");
			}
		}
		if (input_[pos_] == '0') {
			pos_++;
			if (pos_ < end_pos_ && std::isdigit(input_[pos_]))
				throw std::invalid_argument(_("JSON: unknown value token (numbers cannot begin with 0)"));
			return Value(long(0));
		}

		size_t number_pos = pos_;
		bool is_real_number = false;
		while (number_pos < end_pos_) {
			if (std::isdigit(input_[number_pos])) {
				++number_pos;
				continue;
			}
			if (input_[number_pos] == '.' || input_[number_pos] == 'e' || input_[number_pos] == 'E' || input_[number_pos] == '+') {
				is_real_number = true;
				++number_pos;
				continue;
			}
			break;
		}

		std::string num_str = std::string(&input_[pos_], number_pos - pos_);
		if (!is_real_number) {
			size_t idx = 0;
			long integer_number = std::stol(num_str, &idx);
			if (idx != num_str.length()) {
				throw std::invalid_argument(_("JSON: invalid token for number (extra appended characters)"));
			}
			if (negative)
				integer_number = -integer_number;
			pos_ = number_pos;
			return Value(integer_number);
		} else {
			size_t idx = 0;
			double real_number = std::stod(num_str, &idx);
			if (idx != num_str.length()) {
				throw std::invalid_argument(_("JSON: invalid token for real number (extra appended characters)"));
			}
			if (negative)
				real_number = -real_number;
			pos_ = number_pos;
			return Value(real_number);
		}
	}

	const std::string keyword = fetch_keyword();
	if (keyword == "false")
		return Value(false);
	if (keyword == "true")
		return Value(true);
	if (keyword == "null")
		return Value();
	synfig::error(_("JSON: unknown value token"));
	throw std::runtime_error(_("JSON: unknown value token"));
}

Value
Parser::parse(const std::string& json_string)
{
	Parser parser(json_string.c_str(), json_string.size());
	parser.skip_whitespace();
	// if (parser.input_[parser.pos_] != '{')
	// 	throw std::runtime_error("Expected object");
	return parser.parse_value();
}

Value
Parser::parse(const synfig::filesystem::Path& json_filepath) {
	auto stream = synfig::FileSystemNative::instance()->get_read_stream(json_filepath.u8string());
	if (!stream) {
		synfig::error(_("Could not open JSON file for reading: %s"), json_filepath.u8_str());
		return Value{};
	}
	std::stringstream buffer;
	buffer << stream->rdbuf();
	return JSON::Parser::parse(buffer.str());
}

std::string
JSON::escape_string(const std::string& str)
{
	std::string value;
	for (char c : str) {
		switch (c) {
		case '"':  value += "\\\""; break;
		case '\\': value += "\\\\"; break;
		case '/':  value += "\\/"; break;
		case '\b': value += "\\b"; break;
		case '\f': value += "\\f"; break;
		case '\n': value += "\\n"; break;
		case '\r': value += "\\r"; break;
		case '\t': value += "\\t"; break;
		default:
			if ((unsigned char)c >= 0x20) {
				value.push_back(c);
			} else {
				char unicode[8];
				snprintf(unicode, 8, "\\u00%02x", (unsigned char)c);
				value += unicode;
			}
		}
	}
	return value;
}

std::string
JSON::stringify(const std::map<std::string, std::string>& obj)
{
	std::string json_data;
	for (const auto& d : obj) {
		json_data += synfig::strprintf("\"%s\":\"%s\",",
									   JSON::escape_string(d.first).c_str(),
									   JSON::escape_string(d.second).c_str());
	}
	if (!json_data.empty())
		json_data.pop_back();
	json_data = "{" + json_data + "}";
	return json_data;
}

std::string
JSON::stringify(const std::vector<std::string>& arr)
{
	std::string json_data;
	for (const auto& e : arr) {
		json_data += synfig::strprintf("\"%s\",", JSON::escape_string(e).c_str());
	}
	if (!json_data.empty())
		json_data.pop_back();
	json_data = "[" + json_data + "]";
	return json_data;
}

std::string
JSON::stringify(const std::string& str)
{
	return synfig::strprintf("\"%s\"", JSON::escape_string(str).c_str());
}

std::string
JSON::stringify(const char* str)
{
	return synfig::strprintf("\"%s\"", JSON::escape_string(str).c_str());
}

std::string
JSON::stringify(bool data)
{
	return data ? "true" : "false";
}

std::string
JSON::stringify(int data)
{
	return std::to_string(data);
}

std::string
JSON::stringify(long data)
{
	return std::to_string(data);
}

std::string
JSON::stringify(double data)
{
	std::ostringstream os;
	synfig::ChangeLocale change_locale(LC_NUMERIC, "C");
	os << data;
	return os.str();
}

std::string
JSON::stringify(std::nullptr_t)
{
	return "null";
}

std::string
JSON::stringify(const Object& obj)
{
	std::string json_data;
	for (const auto& d : obj) {
		json_data += synfig::strprintf("\"%s\":%s,",
									   JSON::escape_string(d.first).c_str(),
									   d.second.stringify().c_str());
	}
	if (!json_data.empty())
		json_data.pop_back();
	json_data = "{" + json_data + "}";
	return json_data;
}

std::string
JSON::stringify(const Array& arr)
{
	std::string json_data;
	for (const auto& e : arr) {
		json_data += synfig::strprintf("%s,", e.stringify().c_str());
	}
	if (!json_data.empty())
		json_data.pop_back();
	json_data = "[" + json_data + "]";
	return json_data;
}

JSON::Value::Value()
	: type_(Type::NIL)
	, primitive_{}
{
}

Value::Value(const std::string& str)
	: type_(Type::STRING)
	, primitive_{}
{
	new(&primitive_.string_) std::string(str);
}

Value::Value(const char* str)
	: type_(Type::STRING)
	, primitive_{}
{
	new(&primitive_.string_) std::string(str);
}

Value::Value(bool data)
	: type_(Type::BOOL)
	, primitive_{}
{
	primitive_.bool_ = data;
}

Value::Value(long data)
	: type_(Type::INT)
	, primitive_{}
{
	primitive_.int_ = data;
}

Value::Value(double data)
	: type_(Type::REAL)
	, primitive_{}
{
	primitive_.real_ = data;
}

Value::Value(const Object& obj)
	: type_(Type::OBJECT)
	, primitive_{}
{
	new(&primitive_.object_) Object(obj);
}

Value::Value(const Array& arr)
	: type_(Type::ARRAY)
	, primitive_{}
{
	new(&primitive_.array_) Array();
	primitive_.array_.reserve(arr.size());
	primitive_.array_.insert(primitive_.array_.begin(), arr.begin(), arr.end());
}

Value::Value(const std::vector<std::string>& arr)
	: type_(Type::ARRAY)
{
	new(&primitive_.array_) Array();
	primitive_.array_.reserve(arr.size());
	for (auto& item : arr)
		primitive_.array_.emplace_back(item);
}

Value::Value(const std::vector<bool>& arr)
	: type_(Type::ARRAY)
	, primitive_{}
{
	new(&primitive_.array_) Array();
	primitive_.array_.reserve(arr.size());
	for (bool item : arr)
		primitive_.array_.emplace_back(item);
}

Value::Value(const std::vector<long>& arr)
	: type_(Type::ARRAY)
	, primitive_{}
{
	new(&primitive_.array_) Array();
	primitive_.array_.reserve(arr.size());
	for (auto& item : arr)
		primitive_.array_.emplace_back(item);
}

Value::Value(const std::vector<double>& arr)
	: type_(Type::ARRAY)
	, primitive_{}
{
	new(&primitive_.array_) Array();
	primitive_.array_.reserve(arr.size());
	for (auto& item : arr)
		primitive_.array_.emplace_back(item);
}

Value::Value(const Value& v)
{
	type_ = v.type_;
	switch (type_) {
	case Type::ARRAY:
		new(&primitive_.array_) Array(v.primitive_.array_);
		break;
	case Type::OBJECT:
		new(&primitive_.object_) Object(v.primitive_.object_);
		break;
	case Type::STRING:
		new(&primitive_.string_) std::string(v.primitive_.string_);
		break;
	case Type::NIL:
		break;
	case Type::BOOL:
		primitive_.bool_ = v.primitive_.bool_;
		break;
	case Type::INT:
		primitive_.int_ = v.primitive_.int_;
		break;
	case Type::REAL:
		primitive_.real_ = v.primitive_.real_;
		break;
	default:
		type_ = Type::NIL;
		break;
	}
}

Value::Value(Value&& v)
{
	type_ = Type::NIL;
	*this = std::move(v);
	// type_ = v.type_;
	// switch (type_) {
	// case Type::ARRAY:
	// 	primitive_.array_ = std::move(v.primitive_.array_);
	// 	break;
	// case Type::OBJECT:
	// 	primitive_.object_ = std::move(v.primitive_.object_);
	// 	break;
	// case Type::STRING:
	// 	primitive_.string_ = std::move(v.primitive_.string_);
	// 	break;
	// case Type::NIL:
	// 	break;
	// case Type::BOOL:
	// 	primitive_.bool_ = v.primitive_.bool_;
	// 	break;
	// case Type::INT:
	// 	primitive_.int_ = v.primitive_.int_;
	// 	break;
	// case Type::REAL:
	// 	primitive_.real_ = v.primitive_.real_;
	// 	break;
	// default:
	// 	type_ = Type::NIL;
	// 	break;
	// }
}

Value& Value::operator=(const Value& v)
{
	if (type_ != v.type_) {
		// Explicit destroy
		if (type_ == Type::ARRAY)
			primitive_.array_.~Array();
		if (type_ == Type::OBJECT)
			primitive_.object_.~Object();
		if (type_ == Type::STRING)
			primitive_.string_.~String(); // primitive_.string_.std::string::~string()

		// Explicit construct
		if (v.type_ == Type::ARRAY)
			new(&primitive_.array_) Array(v.primitive_.array_);
		if (v.type_ == Type::OBJECT)
			new(&primitive_.object_) Object(v.primitive_.object_);
		if (v.type_ == Type::STRING)
			new(&primitive_.string_) std::string(v.primitive_.string_);
	}

	type_ = v.type_;

	switch (type_) {
	case Type::ARRAY:
	case Type::OBJECT:
	case Type::STRING:
		// Already done on constructing
		break;
	case Type::NIL:
		break;
	case Type::BOOL:
		primitive_.bool_ = v.primitive_.bool_;
		break;
	case Type::INT:
		primitive_.int_ = v.primitive_.int_;
		break;
	case Type::REAL:
		primitive_.real_ = v.primitive_.real_;
		break;
	default:
		type_ = Type::NIL;
	}

	return *this;
}

Value& Value::operator=(Value&& v)
{
	if (type_ != v.type_) {
		// Explicit destroy
		if (type_ == Type::ARRAY)
			primitive_.array_.~Array();
		if (type_ == Type::OBJECT)
			primitive_.object_.~Object();
		if (type_ == Type::STRING)
			primitive_.string_.~String();
	}

	bool valid_type = true;
	switch (v.type_) {
	case Type::ARRAY:
		if (type_ == Type::ARRAY)
			primitive_.array_ = std::move(v.primitive_.array_);
		else
			new(&primitive_.array_) Array(v.primitive_.array_);
		break;
	case Type::OBJECT:
		if (type_ == Type::OBJECT)
			primitive_.object_ = std::move(v.primitive_.object_);
		else
			new(&primitive_.object_) Object(v.primitive_.object_);
		break;
	case Type::STRING:
		if (type_ == Type::STRING)
			primitive_.string_ = std::move(v.primitive_.string_);
		else
			new(&primitive_.string_) std::string(v.primitive_.string_);
		break;
	case Type::NIL:
		break;
	case Type::BOOL:
		primitive_.bool_ = v.primitive_.bool_;
		break;
	case Type::INT:
		primitive_.int_ = v.primitive_.int_;
		break;
	case Type::REAL:
		primitive_.real_ = v.primitive_.real_;
		break;
	default:
		valid_type = false;
	}

	type_ = valid_type ? v.type_ : Type::NIL;

	return *this;
}

JSON::Value::~Value()
{
	if (type_ == Type::ARRAY)
		primitive_.array_.~Array();
	if (type_ == Type::OBJECT)
		primitive_.object_.~Object();
	if (type_ == Type::STRING)
		primitive_.string_.~String();
}

Value::Type
Value::get_type() const
{
	return type_;
}

bool
Value::is_array() const
{
	return type_ == Type::ARRAY;
}

bool
Value::is_object() const
{
	return type_ == Type::OBJECT;
}

bool
Value::is_string() const
{
	return type_ == Type::STRING;
}

bool
Value::is_null() const
{
	return type_ == Type::NIL;
}

bool
Value::is_bool() const
{
	return type_ == Type::BOOL;
}

bool
Value::is_number() const
{
	return type_ == Type::INT || type_ == Type::REAL;
}

bool
Value::is_int() const
{
	return type_ == Type::INT;
}

bool
Value::is_real() const
{
	return type_ == Type::REAL;
}

Array
Value::get_array() const
{
	if (is_array())
		return primitive_.array_;
	throw std::logic_error(synfig::strprintf(_("expected JSON array data, but it is %s"), _(get_type_name(type_))));
}

Object
Value::get_object() const
{
	if (is_object())
		return primitive_.object_;
	throw std::logic_error(synfig::strprintf(_("expected JSON object data, but it is %s"), _(get_type_name(type_))));
}

std::string
Value::get_string() const
{
	if (is_string())
		return primitive_.string_;
	throw std::logic_error(synfig::strprintf(_("expected JSON string data, but it is %s"), _(get_type_name(type_))));
}

bool
Value::get_bool() const
{
	if (is_bool())
		return primitive_.bool_;
	throw std::logic_error(synfig::strprintf(_("expected JSON bool value, but it is %s"), _(get_type_name(type_))));
}

double
Value::get_number() const
{
	if (is_int())
		return primitive_.int_;
	if (is_real())
		return primitive_.real_;
	throw std::logic_error(synfig::strprintf(_("expected JSON number value, but it is %s"), _(get_type_name(type_))));
}

long
Value::get_int() const
{
	if (is_int())
		return primitive_.int_;
	throw std::logic_error(synfig::strprintf(_("expected JSON number value, but it is %s"), _(get_type_name(type_))));
}

double
Value::get_real() const
{
	if (is_real())
		return primitive_.real_;
	throw std::logic_error(synfig::strprintf(_("expected JSON number value, but it is %s"), _(get_type_name(type_))));
}

size_t
Value::size() const
{
	if (is_array())
		return primitive_.array_.size();
	if (is_object())
		return primitive_.object_.size();
	throw std::logic_error(synfig::strprintf(_("expected JSON array or object, but it is %s"), _(get_type_name(type_))));
}

bool
Value::empty() const
{
	if (is_array())
		return primitive_.array_.empty();
	if (is_object())
		return primitive_.object_.empty();
	if (is_string())
		return primitive_.string_.empty();
	if (is_null())
		return true;
	throw std::logic_error(synfig::strprintf(_("expected JSON array, object pr string, but it is %s"), _(get_type_name(type_))));
}

bool
Value::has_key(const std::string& key) const
{
	if (is_object())
		return primitive_.object_.find(key) != primitive_.object_.end();
	throw std::logic_error(synfig::strprintf(_("expected JSON object, but it is %s"), _(get_type_name(type_))));
}

bool
Value::operator==(const Value& other) const
{
	if (is_number() && other.is_number())
		return get_number() == other.get_number();

	if (type_ != other.type_)
		return false;

	switch (type_) {
	case JSON::Value::Type::ARRAY:
		return primitive_.array_ == other.primitive_.array_;
	case JSON::Value::Type::OBJECT:
		return primitive_.object_ == other.primitive_.object_;
	case JSON::Value::Type::STRING:
		return primitive_.string_ == other.primitive_.string_;
	case JSON::Value::Type::NIL:
		return true;
	case JSON::Value::Type::BOOL:
		return primitive_.bool_ == other.primitive_.bool_;
	case JSON::Value::Type::INT:
		return primitive_.int_ == other.primitive_.int_;
	case JSON::Value::Type::REAL:
		return primitive_.real_ == other.primitive_.real_;
	}

	return false;
}

std::string
Value::stringify() const
{
	switch (type_) {
	case Type::ARRAY:
		return JSON::stringify(primitive_.array_);
	case Type::OBJECT:
		return JSON::stringify(primitive_.object_);
	case Type::STRING:
		return JSON::stringify(primitive_.string_);
	case Type::NIL:
		return "null";
	case Type::BOOL:
		return JSON::stringify(primitive_.bool_);
	case Type::INT:
		return JSON::stringify(primitive_.int_);
	case Type::REAL:
		return JSON::stringify(primitive_.real_);
	}
	return "<unknown json data type>";
}

void
Value::clear()
{
	switch (type_) {
	case JSON::Value::Type::ARRAY:
		primitive_.array_.clear();
		break;
	case JSON::Value::Type::OBJECT:
		primitive_.object_.clear();
		break;
	case JSON::Value::Type::STRING:
		primitive_.string_.clear();
		break;
	case JSON::Value::Type::NIL:
		break;
	case JSON::Value::Type::BOOL:
		primitive_.bool_ = false;
		break;
	case JSON::Value::Type::INT:
		primitive_.int_ = 0;
		break;
	case JSON::Value::Type::REAL:
		primitive_.real_ = 0;
		break;
	}
}

void
Value::push(const Value& v)
{
	if (is_array())
		primitive_.array_.push_back(v);
	throw std::logic_error(synfig::strprintf(_("expected JSON array to push an item, but it is %s"), _(get_type_name(type_))));
}

void
Value::push(Value&& v)
{
	if (is_array())
		primitive_.array_.push_back(std::move(v));
	throw std::logic_error(synfig::strprintf(_("expected JSON array to push an item, but it is %s"), _(get_type_name(type_))));
}

const Value&
Value::at(int index)
{
	if (is_array())
		return primitive_.array_.at(index);
	throw std::logic_error(synfig::strprintf(_("expected JSON array to fetch an item, but it is %s"), _(get_type_name(type_))));
}

Value&
Value::operator[] (int index)
{
	if (is_array())
		return primitive_.array_[index];
	throw std::logic_error(synfig::strprintf(_("expected JSON array to fetch an item, but it is %s"), _(get_type_name(type_))));
}

const Value&
Value::operator[] (int index) const
{
	if (is_array())
		return primitive_.array_[index];
	throw std::logic_error(synfig::strprintf(_("expected JSON array to fetch an item, but it is %s"), _(get_type_name(type_))));
}

const Value&
Value::at(const std::string& key)
{
	if (is_object())
		return primitive_.object_.at(key);
	throw std::logic_error(synfig::strprintf(_("expected JSON object to fetch item '%s', but it is %s"), key.c_str(), get_type_name(type_)));
}

Value& Value::operator[] (const std::string& key)
{
	if (is_object())
		return primitive_.object_[key];
	throw std::logic_error(synfig::strprintf(_("expected JSON object to fetch item '%s', but it is %s"), key.c_str(), get_type_name(type_)));
}

const Value& Value::operator[] (const std::string& key) const
{
	if (is_object())
		return primitive_.object_.at(key);
	throw std::logic_error(synfig::strprintf(_("expected JSON object to fetch item '%s', but it is %s"), key.c_str(), get_type_name(type_)));
}
