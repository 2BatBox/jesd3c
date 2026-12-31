#pragma once

#include <cstdlib>
#include <cctype>

class Tokenizer {

	static const char STX = 0x02;
	static const char ETX = 0x03;

	enum FieldType : char {
		FIELD_RESERVED      = '#', // See 4.1 General Field Syntax.
		FIELD_UNKNOWN       = '?', // See 4.1 General Field Syntax.

		FIELD_NOTE          = 'N', // See 5.2 Note (N).
		FIELD_DEVICE_DEF    = 'D', // See 5.3 Device Definitition (D).
		FIELD_VALUE_FUSES   = 'f', // See 5.4 Values (QF, QP, QV).
		FIELD_VALUE_PINS    = 'p', // See 5.4 Values (QF, QP, QV).
		FIELD_VALUE_VECTORS = 'q', // See 5.4 Values (QF, QP, QV).

		FIELD_FUSE_DEFAULT  = 'F', // See 6.2 Fuse Default State (F).
		FIELD_FUSE_LIST     = 'L', // See 6.3 Fuse List (L).
		FIELD_FUSE_CHECKSUM = 'C', // See 6.4 Fuse Checksum (C).
		FIELD_FUSE_ELEC_BIN = 'E', // See 6.5 Electrical Fuse Data (E, EH).
		FIELD_FUSE_ELEC_HEX = 'e', // See 6.5 Electrical Fuse Data (E, EH).
		FIELD_USER_DATA_BIN = 'U', // See 6.6 User Data (U, UA, UH).
		FIELD_USER_DATA_TXT = 'a', // See 6.6 User Data (U, UA, UH).
		FIELD_USER_DATA_HEX = 'h', // See 6.6 User Data (U, UA, UH).
		FIELD_DEVICE_ID     = 'J', // See 6.7 Device Identification. (J).

		FIELD_TEST_DEFAULT  = 'X', // See 7.2 Default Test Condition. (X).
		FIELD_TEST_VECTOR   = 'V', // See 7.3 Test Vector. (V).
		FIELD_TEST_PIN      = 'P', // See 7.4 Pin Sequence. (P).

		FIELD_FUSE_SECURITY = 'G', // See 8.1 Security Fuse (G).
		FIELD_SIG_INPUT     = 'S', // See 8.2 Signature analisys Test (S, R, T).
		FIELD_SIG_RESULT    = 'R', // See 8.2 Signature analisys Test (S, R, T).
		FIELD_SIG_CYCLES    = 'T', // See 8.2 Signature analisys Test (S, R, T).
		FIELD_ACCESS_TIME   = 'A', // See 8.3 Access Time (A).
	};

	enum TokenType : char {
		START_OF_TEXT       = '>',  // See 3.1 Protocol Syntax.
		END_OF_TEXT         = '<',  // See 3.1 Protocol Syntax.
		FIELD               = 'F',
		SPACE               = '_',  // ' ', '\t', '\r', '\n'
		NUMBER              = 'N',  // Any HEX digits sequence.
		STRING              = 'S',  // Any printable characters except spaces and '*'.
		UNKNOWN             = 'U',  // Any other characters.
		END_OF_STRING       = '.'   // The end of the string has been reached.
	};

	const char* _str;
	size_t _chars_left;
	size_t _token_len;
	TokenType _token_type;
	FieldType _field_type;

public:

	Tokenizer(const char* str, const size_t str_len) noexcept : _str(str), _chars_left(str_len), _token_len(0), _token_type(TokenType::UNKNOWN) {}

	~Tokenizer() noexcept = default;

	TokenType token_type() const noexcept   { return _token_type; }
	FieldType field_type() const noexcept   { return _field_type; }
	const char* token_data() const noexcept { return _str; }
	size_t token_data_len() const noexcept  { return _token_len; }

	bool token_read() {
		skip_token();
		if(_chars_left) {
			read_token();
		} else {
			set_token(TokenType::END_OF_STRING, 0u);
		}
		return _token_len > 0;
	}

private:

	void read_token() noexcept {
		const char ch = *_str;
		switch (ch) {
			case STX:
				set_token(TokenType::START_OF_TEXT, 1u);
				break;

			case ETX:
				set_token(TokenType::END_OF_TEXT, 1u);
				break;

			case '*':
				read_field_name();
				break;

			case ' ' :
			case '\t' :
			case '\r' :
			case '\n' :
				set_token(TokenType::SPACE, acc_space());
				break;

			default:
				if(isprint(static_cast<unsigned char>(ch))) {
					set_token(TokenType::STRING, acc_string());
					if(is_token_number()) {
						_token_type = TokenType::NUMBER;
					}
				} else {
					set_token(TokenType::UNKNOWN, 1u);
				}
				break;
		}
	}

	void read_field_name() noexcept {
		// Put '*' to the token.
		size_t offset = 1u;

		// Put all the spaces between '*' and the field name to the token.
		while((offset < _chars_left) && isspace(static_cast<unsigned char>(_str[offset]))) {
			++offset;
		}

		// Put the field name to the token.
		FieldType field_type = FieldType::FIELD_UNKNOWN;
		
		if(offset < _chars_left) {
			const char fchar_first = _str[offset];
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
				case FieldType::FIELD_ACCESS_TIME:
					field_type = static_cast<FieldType>(fchar_first);
					break;

				case 'B':
				case 'H':
				case 'I':
				case 'K':
				case 'M':
				case 'O':
				case 'W':
				case 'Y':
				case 'Z':
					field_type = FieldType::FIELD_RESERVED;
					break;

				case 'Q':
					++offset;
					if(offset < _chars_left) {
						const char fchar_second = _str[offset];
						switch(fchar_second) {
							case 'F': field_type = FieldType::FIELD_VALUE_FUSES; break;
							case 'P': field_type = FieldType::FIELD_VALUE_PINS; break;
							case 'V': field_type = FieldType::FIELD_VALUE_VECTORS; break;

							default:
								break;
						}
					}
					break;

				case FieldType::FIELD_FUSE_ELEC_BIN:
					field_type = FieldType::FIELD_FUSE_ELEC_BIN;
					if(((offset + 1u) < _chars_left) && (_str[offset + 1u] == 'H')) {
						++offset;
						field_type = FieldType::FIELD_FUSE_ELEC_HEX;
					}
					break;

				case FieldType::FIELD_USER_DATA_BIN:
					field_type = FieldType::FIELD_USER_DATA_BIN;
					if(((offset + 1u) < _chars_left) && ((_str[offset + 1u] == 'A') || (_str[offset + 1u] == 'H'))) {
						++offset;
						field_type = (_str[offset] == 'A') ? FieldType::FIELD_USER_DATA_TXT : FieldType::FIELD_USER_DATA_HEX;
					}
					break;

				default:
					break;
			}

			if(field_type != FieldType::FIELD_UNKNOWN) {
				++offset;
			}
			set_token(TokenType::FIELD, offset, field_type);
			
		} else {
			fprintf(stderr, "Unexptected end of the string!\n");
			set_token(TokenType::UNKNOWN, offset);
		}

	}

	size_t acc_space() const noexcept {
		size_t offset = 1u;
		while((offset < _chars_left) && (_str[offset] != '*') && isspace(static_cast<unsigned char>(_str[offset]))) {
			offset++;
		}
		return offset;
	}

	size_t acc_string() const noexcept {
		size_t offset = 1u;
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

	void set_token(const TokenType token_type, const size_t str_len, const FieldType field_type = FieldType::FIELD_UNKNOWN) noexcept {
		_token_type = token_type;
		_token_len = str_len;
		_field_type = field_type;
	}

	void skip_token() noexcept {
		_str += _token_len;
		_chars_left -= _token_len;
		_token_len = 0;
	}

	bool is_token_number() const {
		bool result = true;
		size_t offset = 0;
		while((offset < _token_len) && result) {
			result = isxdigit(static_cast<unsigned char>(_str[offset]));
			++offset;
		}
		return result;
	}

};
