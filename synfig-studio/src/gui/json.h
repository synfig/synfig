/* === S Y N F I G ========================================================= */
/*!	\file gui/json.h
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

/* === S T A R T =========================================================== */

#ifndef SYNFIG_STUDIO_JSON_H
#define SYNFIG_STUDIO_JSON_H

/* === H E A D E R S ======================================================= */

#include <map>
#include <string>
#include <vector>

#include <synfig/filesystem_path.h>

/* === M A C R O S ========================================================= */

/* === T Y P E D E F S ===================================================== */

/* === C L A S S E S & S T R U C T S ======================================= */

namespace JSON {

class Value;
typedef std::vector<Value> Array;
typedef std::map<std::string, Value> Object;

class Parser {
public:
	static Value parse(const std::string& json_string);
	static Value parse(const synfig::filesystem::Path& json_filepath);

private:
	const char* input_;
	size_t pos_;
	size_t end_pos_;

	explicit Parser(const char* input, size_t length) : input_(input), pos_(0), end_pos_(length) {}
	void skip_whitespace();
	std::string parse_string();
	Object parse_object();
	Array parse_array();
	std::string fetch_keyword();
	Value parse_value();
};

/** Escape UTF-8 string to JSON string */
std::string escape_string(const std::string& str);

/** Convert a JSON 'object' to JSON string {"key1":"value1","key2":"value2"} */
std::string stringify(const std::map<std::string, std::string>& obj);
/** Convert a JSON 'array' to JSON string ["value1","value2"] */
std::string stringify(const std::vector<std::string>& arr);
/** Convert a string value to JSON string "multiple\\nlines." (quotes + escapes) */
std::string stringify(const std::string& str);
/** Convert a string value to JSON string "multiple\\nlines." (quotes + escapes) */
std::string stringify(const char* str);
/** Convert a boolean value to JSON token: true or false */
std::string stringify(bool data);
/** Convert an integer number to JSON string representation */
std::string stringify(int data);
/** Convert an long integer number to JSON string representation */
std::string stringify(long data);
/** Convert a real number to JSON string representation */
std::string stringify(double data);
/** Convert a null value to JSON string representation: null */
std::string stringify(std::nullptr_t data);

/** Convert a JSON object to JSON string {"key1":"value1","key2":value2} */
std::string stringify(const Object& obj);
/** Convert a JSON array to JSON string ["value1","value2"] */
std::string stringify(const Array& arr);


class Value {
public:
	enum class Type {
		ARRAY,
		OBJECT,
		STRING,
		NIL,
		BOOL,
		INT,
		REAL,
	};

	Value();
	Value(const std::string& str);
	Value(const char* str);
	Value(bool data);
	Value(long data);
	Value(double data);
	Value(const Object& obj);
	Value(const Array& arr);
	Value(const std::vector<std::string>& arr);
	Value(const std::vector<bool>& arr);
	Value(const std::vector<long>& arr);
	Value(const std::vector<double>& arr);

	Value(const Value& v);
	Value(Value&& v);
	Value& operator=(const Value& v);
	Value& operator=(Value&& v);

	~Value();

	Type get_type() const;
	bool is_array() const;
	bool is_object() const;
	bool is_string() const;
	bool is_null() const;
	bool is_bool() const;
	bool is_number() const;
	bool is_int() const;
	bool is_real() const;

	Array get_array() const;
	Object get_object() const;
	std::string get_string() const;
	bool get_bool() const;
	double get_number() const;
	long get_int() const;
	double get_real() const;

	size_t size() const;
	bool empty() const;
	bool has_key(const std::string& key) const;

	bool operator==(const Value& other) const;
	bool operator!=(const Value& other) const { return !(*this == other); }

	std::string stringify() const;

	void clear();

	void push(const Value& v);
	void push(Value&& v);

	const Value& at(int index);
	Value& operator[] (int index);
	const Value& operator[] (int index) const;

	const Value& at(const std::string& key);
	Value& operator[] (const std::string& key);
	const Value& operator[] (const std::string& key) const;
	//
	// class iterator
	// 	: public std::iterator<
	// 		  std::input_iterator_tag, // iterator_category
	// 		  Value,                   // value_type
	// 		  long,                    // difference_type
	// 		  const Value*,            // pointer
	// 		  Value&                   // reference
	// 	  >
	// {
	// public:
	// 	explicit iterator(long _num = 0) : num(_num) {}
	// 	iterator& operator++() { if (type_ == Type::ARRAY) ++arr_iterator_; else ++obj_iterator_; return *this; }
	// 	iterator operator++(int) { iterator retval = *this; ++(*this); return retval; }
	// 	bool operator==(iterator other) const { if (type_ != other.type_) return false; if (type_ == Type::ARRAY) return *arr_iterator_ == *other.arr_iterator_; return *obj_iterator_ == *other.obj_iterator_; }
	// 	bool operator!=(iterator other) const { return !(*this == other); }
	// 	reference operator*() const { if (type_ == Type::ARRAY) return *arr_iterator_; return obj_iterator_->second; }
	// private:
	// 	enum class Type {
	// 		ARRAY,
	// 		OBJECT
	// 	} type_;
	// 	Array::iterator arr_iterator_;
	// 	Object::iterator obj_iterator_;
	// };
	//
	//
	// //! Return the first Canvas layer list iterator.
	// /*! It is just a wrap to std::begin() for CanvasBase. */
	// iterator begin() noexcept;
	// //! Return the first Canvas layer list const_iterator.
	// /*! It is just a wrap to std::begin() for CanvasBase. */
	// const_iterator begin() const noexcept;
	// const_iterator cbegin() const noexcept;
	// //! Returns the last Canvas layer list iterator. Notice that it
	// /*! overrides the std::end() member that would return an iterator
	//  * just past the last element of the list.*/
	// iterator end() noexcept;
	// //! Returns the last Canvas layer list const_iterator. Notice that it
	// /*! overrides the std::end() member that would return an iterator
	//  * just past the last element of the list.*/
	// const_iterator end() const noexcept;
	// const_iterator cend() const noexcept;
	// //! Returns the last Canvas layer list reverse iterator. Notice that it
	// /*! overrides the std::rbegin() member that would return an iterator
	//  * just past the last element of the list.*/
	// reverse_iterator rbegin() noexcept;
	// //! Returns the last Canvas layer list reverse const iterator. Notice that it
	// /*! overrides the std::rbegin() member that would return an iterator
	//  * just past the last element of the list.*/
	// const_reverse_iterator rbegin() const noexcept;
	// const_reverse_iterator crbegin() const noexcept;
	// //! Returns the first Canvas layer list reverse iterator.
	// /*! It is just a wrap to std::rend() for CanvasBase.*/
	// reverse_iterator rend() noexcept;
	// //! Returns the first Canvas layer list reverse const iterator.
	// /*! It is just a wrap to std::rend() for CanvasBase.*/
	// const_reverse_iterator rend() const noexcept;
	// const_reverse_iterator crend() const noexcept;
	// //! Returns first layer in Canvas layer stack
	// etl::handle<Layer> &front();
	// //! Returns first layer in Canvas layer stack
	// const etl::handle<Layer> &front()const;
	// //! Returns last layer in Canvas layer stack
	// etl::handle<Layer> &back();
	// //! Returns last layer in Canvas layer stack
	// const etl::handle<Layer> &back()const;

private:
	Type type_;

	union Primitive {
		Array array_;
		Object object_;
		std::string string_;
		bool bool_;
		long int_;
		double real_;
		Primitive() {}
		~Primitive(){}
	} primitive_;
};

}

#endif // JSON_H
