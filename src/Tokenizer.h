#pragma once

#include "jesd3c.h"

#include <cstdlib>
#include <cctype>

namespace jesd3c {

struct Tokenizer {

	enum class TokenType : char {
		DOCUMENT_START = '>',    // See 3.1 Protocol Syntax.
		DOCUMENT_STOP = '<',      // See 3.1 Protocol Syntax.
		FIELD_START = 'F',
		FIELD_STOP = '*',
		SPACE = '_',            // ' ', '\t', '\r', '\n'
		NUMBER = 'N',           // Any HEX digits sequence.
		STRING = 'S',           // Any printable characters except spaces and '*'.
		END_OF_STRING = '.',    // The end of the string has been reached.
		UNKNOWN = 'U'           // Any unknown characters.
	};

	static const char* token_type_name(const TokenType type) {
		switch(type) {
			case TokenType::DOCUMENT_START : return "DOCUMENT_START";
			case TokenType::DOCUMENT_STOP : return "DOCUMENT_STOP";
			case TokenType::FIELD_START : return "FIELD_START";
			case TokenType::FIELD_STOP : return "FIELD_STOP";
			case TokenType::SPACE : return "SPACE";
			case TokenType::NUMBER : return "NUMBER";
			case TokenType::STRING : return "STRING";
			case TokenType::UNKNOWN : return "UNKNOWN";
			case TokenType::END_OF_STRING : return "END_OF_STRING";
			default:  return "?";
		}
	}

protected:

	const char* _str;
	size_t _chars_left;
	size_t _token_len;
	TokenType _token_type;
	FieldType _field_type;
	size_t _line;

public:

	Tokenizer(const char* str, const size_t str_len) noexcept:
		_str(str), _chars_left(str_len), _token_len(0), _token_type(TokenType::UNKNOWN), _field_type(FieldType::FIELD_UNKNOWN), _line(1u) {}

	~Tokenizer() noexcept = default;

	TokenType token_type() const noexcept   { return _token_type; }
	FieldType field_type() const noexcept   { return _field_type; }
	const char* token_data() const noexcept { return _str; }
	size_t token_data_len() const noexcept  { return _token_len; }
	size_t line() const noexcept            { return _line; }

	bool token_read() {
		skip_token();
		if(_chars_left) {
			token_next();
		} else {
			set_token(TokenType::END_OF_STRING, 0u);
		}
		return _token_len > 0;
	}

protected:

	void token_next() noexcept {
		const char ch = *_str;
		switch(ch) {
			case DOCUMENT_START:    set_token(TokenType::DOCUMENT_START, 1u); break;
			case DOCUMENT_STOP:     set_token(TokenType::DOCUMENT_STOP, 1u); break;
			case FIELD_TERMINATOR:  set_token(TokenType::FIELD_STOP, acc_space(1u)); break;

			case ' ' :
			case '\t' :
			case '\r' :
			case '\n' :
				set_token(TokenType::SPACE, acc_space(1u));
				break;

			default:
				if(_token_type == TokenType::FIELD_STOP) {
					read_field_name();
				} else if(isprint(static_cast<unsigned char>(ch))) {
					set_token(TokenType::STRING, acc_string(1u));
					if(is_number_token()) {
						_token_type = TokenType::NUMBER;
					}
				} else {
					set_token(TokenType::UNKNOWN, 1u);
				}
				break;
		}
		update_line();
		printf("> [ %c : %c ] line:%zu '%.*s'\n", _token_type, _field_type, _line, static_cast<int>(_token_len), _str);
	}

	void read_field_name() noexcept {
		size_t offset = 0;
		FieldType field_type = FieldType::FIELD_UNKNOWN;

		if(offset < _chars_left) {
			const char fchar_first = _str[offset];
			++offset;

			switch(fchar_first) {
				case FieldType::FIELD_NOTE:
				case FieldType::FIELD_DEVICE_DEF:
				case FieldType::FIELD_FUSE_DEFAULT:
				case FieldType::FIELD_FUSE_LIST:
				case FieldType::FIELD_FUSE_CHECKSUM:
				case FieldType::FIELD_DEVICE_ID:
				case FieldType::FIELD_TEST_DEFAULT:
				case FieldType::FIELD_TEST_VECTOR:
				case FieldType::FIELD_TEST_PIN:
				case FieldType::FIELD_FUSE_SECURITY:
				case FieldType::FIELD_SIG_INPUT:
				case FieldType::FIELD_SIG_RESULT:
				case FieldType::FIELD_SIG_CYCLES:
				case FieldType::FIELD_ACCESS_TIME: field_type = static_cast<FieldType>(fchar_first);
					break;

				case 'B':
				case 'H':
				case 'I':
				case 'K':
				case 'M':
				case 'O':
				case 'W':
				case 'Y':
				case 'Z': field_type = FieldType::FIELD_RESERVED;
					break;

				case 'Q':
					if(offset < _chars_left) {
						const char fchar_second = _str[offset];
						switch(fchar_second) {
							case 'F': field_type = FieldType::FIELD_VALUE_FUSES; ++offset; break;
							case 'P': field_type = FieldType::FIELD_VALUE_PINS; ++offset; break;
							case 'V': field_type = FieldType::FIELD_VALUE_VECTORS; ++offset; break;
							default: break;
						}
					}
					break;

				case FieldType::FIELD_FUSE_ELEC_BIN: field_type = FieldType::FIELD_FUSE_ELEC_BIN;
					if((offset < _chars_left) && (_str[offset] == 'H')) {
						field_type = FieldType::FIELD_FUSE_ELEC_HEX;
						++offset;
					}
					break;

				case FieldType::FIELD_USER_DATA_BIN: field_type = FieldType::FIELD_USER_DATA_BIN;
					if((offset < _chars_left) && ((_str[offset] == 'A') || (_str[offset] == 'H'))) {
						field_type = (_str[offset] == 'A') ? FieldType::FIELD_USER_DATA_TXT : FieldType::FIELD_USER_DATA_HEX;
						++offset;
					}
					break;

				default: break;
			}
			set_token(TokenType::FIELD_START, offset, field_type);
		} else {
			set_token(TokenType::UNKNOWN, offset);
		}
	}

	size_t acc_space(size_t offset) noexcept {
		while((offset < _chars_left) && isspace(static_cast<unsigned char>(_str[offset]))) {
			++offset;
		}
		return offset;
	}

	size_t acc_string(size_t offset) const noexcept {
		while(
			(offset < _chars_left) &&
			(_str[offset] != '*') &&
			isprint(static_cast<unsigned char>(_str[offset])) &&
			(not isspace(static_cast<unsigned char>(_str[offset])))
			) {
			offset++;
		}
		return offset;
	}

	void set_token(const TokenType token_type, const size_t str_len) noexcept {
		_token_type = token_type;
		_token_len = str_len;
	}

	void set_token(const TokenType token_type, const size_t str_len, const FieldType field_type) noexcept {
		set_token(token_type, str_len);
		_field_type = field_type;
	}

	void skip_token() noexcept {
		_str += _token_len;
		_chars_left -= _token_len;
		_token_len = 0;
	}

	bool is_number_token() const {
		bool result = true;
		size_t offset = 0;
		while((offset < _token_len) && result) {
			result = isxdigit(static_cast<unsigned char>(_str[offset]));
			++offset;
		}
		return result;
	}

	void update_line() {
		size_t offset = 0;
		while(offset < _token_len) {
			switch(_str[offset]) {
				case '\r':
					if((offset + 1u == _token_len) || (_str[offset + 1u] != '\n')){
						++_line;
					}
					break;

				case '\n':
					++_line;
					break;

				default:
					break;
			}
			++offset;
		}
	}

};

} // namespace jesd3c