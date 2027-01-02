#pragma once

#include <cstdint>
#include <string>
#include <cstdio>
#include <charconv>

#include "Tokenizer.h"

namespace jesd3c {

struct Reader {

	struct Listener {

		virtual ~Listener() {};

		virtual void document_start() = 0;
		virtual void document_stop(jesd3c::Checksum_t checksum) = 0;
		virtual void document_failure() = 0;

		virtual void field_design_spec(const jesd3c::String_t& val) = 0;

		virtual void field_note(const jesd3c::String_t& val) = 0;
		virtual void field_device_def(const jesd3c::String_t& val) = 0;
		virtual void field_value_fuses(jesd3c::UInteger_t val) = 0;
		virtual void field_value_pins(jesd3c::UInteger_t val) = 0;
		virtual void field_value_vectors(jesd3c::UInteger_t val) = 0;
		virtual void field_fuse_default(jesd3c::Bit_t val) = 0;
		virtual void field_fuse_list(jesd3c::UInteger_t addr, const jesd3c::BitList_t& val) = 0;
		virtual void field_fuse_checksum(jesd3c::Checksum_t checksum) = 0;
		virtual void field_fuse_electric(const jesd3c::BitList_t& val) = 0;
		virtual void field_fuse_electric(const jesd3c::HexList_t& val) = 0;
		virtual void field_user_data(const jesd3c::BitList_t& val) = 0;
		virtual void field_user_data(const jesd3c::HexList_t& val) = 0;
		virtual void field_user_data(const jesd3c::String_t& val) = 0;

		virtual void field_reserved(const std::string& field_name, const std::string& body) = 0;
		virtual void field_unknown(const std::string& field_name, const std::string& body) = 0;
	};

protected:

	jesd3c::Tokenizer _tknz;
	jesd3c::Reader::Listener& _listener;

public:

	Reader(const char* str, const size_t str_len, jesd3c::Reader::Listener& listener) : _tknz(str, str_len), _listener(listener) {}

	bool parse() {
		std::string design_spec;
		uint16_t doc_checksum = 0;

		bool result = token_wait(Tokenizer::TokenType::DOCUMENT_START);
		if(result) {
			_listener.document_start();
			result = read_field_body(design_spec);
			if(result) {
				_listener.field_design_spec(design_spec);
				result = parse_field_list() && token_check(Tokenizer::TokenType::DOCUMENT_STOP) && read_checksum(doc_checksum);
			}
			if(result) {
				_listener.document_stop(doc_checksum);
			} else {
				_listener.document_failure();
			}
		}
		return result;
	}

	size_t line() const noexcept { return _tknz.line(); }

private:

//	FIELD_DEVICE_ID = 'J',      // See 6.7 Device Identification. (J).
//
//	FIELD_TEST_DEFAULT = 'X',   // See 7.2 Default Test Condition. (X).
//	FIELD_TEST_VECTOR = 'V',    // See 7.3 Test Vector. (V).
//	FIELD_TEST_PIN = 'P',       // See 7.4 Pin Sequence. (P).
//
//	FIELD_FUSE_SECURITY = 'G',  // See 8.1 Security Fuse (G).
//	FIELD_SIG_INPUT = 'S',      // See 8.2 Signature analisys Test (S, R, T).
//	FIELD_SIG_RESULT = 'R',     // See 8.2 Signature analisys Test (S, R, T).
//	FIELD_SIG_CYCLES = 'T',     // See 8.2 Signature analisys Test (S, R, T).
//	FIELD_ACCESS_TIME = 'A',    // See 8.3 Access Time (A).

	bool parse_field_list() {
		String_t body;
		UInteger_t integer;
		Bit_t bit;
		BitList_t bit_list;
		HexList_t hex_list;
		Checksum_t checksum;

		bool result = _tknz.token_read();

		while(result && (_tknz.token_type() == Tokenizer::TokenType::FIELD_START)) {
			const auto field_type = _tknz.field_type();
			std::string field_name(_tknz.token_data(), _tknz.token_data_len());

			body.resize(0);
			integer = 0;
			bit = BIT_LOW;
			bit_list.resize(0);
			hex_list.resize(0);
			checksum = 0;

			switch(field_type) {
				case FieldType::FIELD_VALUE_FUSES: result = read_num_dec(integer); break;
				case FieldType::FIELD_VALUE_PINS: result = read_num_dec(integer); break;
				case FieldType::FIELD_VALUE_VECTORS: result = read_num_dec(integer); break;
				case FieldType::FIELD_FUSE_DEFAULT: result = read_bit(bit); break;
				case FieldType::FIELD_FUSE_LIST: result = read_fuse_list(integer, bit_list); break;
				case FieldType::FIELD_FUSE_CHECKSUM: result = read_checksum(checksum); break;
				case FieldType::FIELD_FUSE_ELEC_BIN: result = read_bit_list(bit_list); break;
				case FieldType::FIELD_FUSE_ELEC_HEX: result = read_hex_list(hex_list); break;
				case FieldType::FIELD_USER_DATA_BIN: result = read_bit_list(bit_list); break;
				case FieldType::FIELD_USER_DATA_HEX: result = read_hex_list(hex_list); break;

				default: result = read_field_body(body); break;
			}

			result = result && token_check(Tokenizer::TokenType::FIELD_STOP);

			if(result) {
				switch(field_type) {
					case FieldType::FIELD_NOTE:             _listener.field_note(body); break;
					case FieldType::FIELD_DEVICE_DEF:       _listener.field_device_def(body); break;
					case FieldType::FIELD_VALUE_FUSES:      _listener.field_value_fuses(integer); break;
					case FieldType::FIELD_VALUE_PINS:       _listener.field_value_pins(integer); break;
					case FieldType::FIELD_VALUE_VECTORS:    _listener.field_value_vectors(integer); break;
					case FieldType::FIELD_FUSE_DEFAULT:     _listener.field_fuse_default(bit); break;
					case FieldType::FIELD_RESERVED:         _listener.field_reserved(field_name, body); break;
					case FieldType::FIELD_UNKNOWN:          _listener.field_unknown(field_name, body); break;
					case FieldType::FIELD_FUSE_LIST:        _listener.field_fuse_list(integer, bit_list); break;
					case FieldType::FIELD_FUSE_CHECKSUM:    _listener.field_fuse_checksum(checksum); break;
					case FieldType::FIELD_FUSE_ELEC_BIN:    _listener.field_fuse_electric(bit_list); break;
					case FieldType::FIELD_FUSE_ELEC_HEX:    _listener.field_fuse_electric(hex_list); break;
					case FieldType::FIELD_USER_DATA_BIN:    _listener.field_user_data(bit_list); break;
					case FieldType::FIELD_USER_DATA_TXT:    _listener.field_user_data(body); break;
					case FieldType::FIELD_USER_DATA_HEX:    _listener.field_user_data(hex_list); break;

					default:
						// TODO:
						break;
				}

				result = _tknz.token_read();
			} else {
				fprintf(stderr, "Line %zu : Field '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
			}

		}
		return result;
	}

	// Token helpers.
	bool token_wait(const Tokenizer::TokenType type) {
		while((_tknz.token_type() != type) && _tknz.token_read());
		const bool result = (_tknz.token_type() == type);
		if(not result) {
			fprintf(stderr, "Line %zu : TokenType '%s' is missed!\n", _tknz.line(), Tokenizer::token_type_name(type));
		}
		return result;
	}

	bool token_check(const Tokenizer::TokenType type) const {
		const bool result = (_tknz.token_type() == type);
		if (not result) {
			fprintf(
				stderr,
				"Line %zu : '%s' was expected, but '%s' was found!\n",
				_tknz.line(),
				Tokenizer::token_type_name(type),
				Tokenizer::token_type_name(_tknz.token_type())
			);
		}
		return result;
	}

	bool token_skip() {
		const bool result = _tknz.token_read();
		if(not result) {
			fprintf(stderr, "Line %zu : Unexpected end of the string!\n", _tknz.line());
		}
		return result;
	}

	bool read_field_body(std::string& body) {
		bool result = _tknz.token_read();
		while(result && (_tknz.token_type() != Tokenizer::TokenType::FIELD_STOP)) {
			body.append(_tknz.token_data(), _tknz.token_data_len());
			result = _tknz.token_read();
		}
		if(not result) {
			fprintf(stderr, "Line %zu : Unexpected end of a field!\n", _tknz.line());
		}
		return result;
	}

	bool read_fuse_list(UInteger_t& addr, BitList_t& val) {
		val.resize(0);
		bool result = read_num_dec(addr) && token_check(Tokenizer::TokenType::SPACE) && read_bit_list(val);
		if(not result) {
			fprintf(stderr, "Line %zu : Fuse list '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	bool read_bit_list(BitList_t& val) {
		bool result = _tknz.token_read() && (_tknz.token_type() == Tokenizer::TokenType::NUMBER);
		while(result && (_tknz.token_type() == Tokenizer::TokenType::NUMBER)) {
			result = parse_bits(val) && _tknz.token_read();
			if(result && (_tknz.token_type() == Tokenizer::TokenType::SPACE)) {
				result = token_skip();
			}
		}
		return result;
	}

	bool read_hex_list(HexList_t& val) {
		bool result = _tknz.token_read() && (_tknz.token_type() == Tokenizer::TokenType::NUMBER);
		while(result && (_tknz.token_type() == Tokenizer::TokenType::NUMBER)) {
			result = parse_hex(val) && _tknz.token_read();
			if(result && (_tknz.token_type() == Tokenizer::TokenType::SPACE)) {
				result = token_skip();
			}
		}
		return result;
	}

	bool read_bit(Bit_t& val) {
		bool result =
			_tknz.token_read() &&
			token_check(Tokenizer::TokenType::NUMBER) &&
			(_tknz.token_data_len() == 1u) &&
			((_tknz.token_data()[0] == '0') || (_tknz.token_data()[0] == '1'));
		if(result) {
			val = (_tknz.token_data()[0] == '1');
			_tknz.token_read();
		} else {
			fprintf(stderr, "Line %zu : Bit '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	bool read_num_dec(UInteger_t& val) {
		bool result =
			_tknz.token_read() &&
			token_check(Tokenizer::TokenType::NUMBER) &&
			parse_unsigned_integer<10>(_tknz.token_data(), _tknz.token_data_len(), val);

		if(result) {
			_tknz.token_read();
		} else {
			fprintf(stderr, "Line %zu : Decimal number '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	bool read_checksum(Checksum_t& val) {
		bool result = _tknz.token_read() && token_check(Tokenizer::TokenType::NUMBER) && parse_checksum(_tknz.token_data(), _tknz.token_data_len(), val);
		if(result) {
			_tknz.token_read();
		} else {
			fprintf(stderr, "Line %zu : Checksum '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	// Parsing token data.

	bool parse_bits(BitList_t& val) const {
		bool result = token_check(Tokenizer::TokenType::NUMBER);
		size_t offset = 0;
		const char* str = _tknz.token_data();
		while(result && (offset < _tknz.token_data_len())) {
			switch(str[offset]) {
				case '0': val.push_back(BIT_LOW); break;
				case '1': val.push_back(BIT_HIGH); break;
				default: result = false; break;
			}
			++offset;
		}

		if(not result) {
			fprintf(stderr, "Line %zu : Bit list '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	bool parse_hex(HexList_t& val) const {
		bool result = token_check(Tokenizer::TokenType::NUMBER);
		size_t offset = 0;
		const char* str = _tknz.token_data();
		while(result && (offset < _tknz.token_data_len())) {
			const auto hchar = char_value_hex(str[offset]);
			result = (hchar < 16u);
			if(result) {
				val.push_back(hchar);
			}
			++offset;
		}

		if(not result) {
			fprintf(stderr, "Line %zu : Bit list '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	template <unsigned BASE, typename std::enable_if<((BASE > 2) && (BASE < 16)), int>::type = 0>
	static bool parse_unsigned_integer(const char* str, size_t str_len, UInteger_t& val) {
		UInteger_t LIMIT_MULT_BASE(UInteger_t(-1) / (UInteger_t(BASE)));
		bool result = (str_len > 0);

		val = 0;
		while(str_len && result) {
			auto ch_idx = char_value_hex(*str);
			result = (ch_idx < BASE);
			result = result || (val > LIMIT_MULT_BASE);
			val *= BASE;
			result = result || ((val + ch_idx) >= val);
			val += ch_idx;
			++str;
			--str_len;
		}
		return result;
	}

	static bool parse_checksum(const char* str, size_t str_len, uint16_t& value) {
		bool result = (str_len >= 4u);
		if(result) {
			str_len = 4u;
			while(str_len && result) {
				auto ch_idx = char_value_hex(*str);
				result = (ch_idx < 16);
				value <<= 4u;
				value |= (ch_idx & 0x0F);
				++str;
				--str_len;
			}
		}
		return result;
	}

	static size_t char_value_hex(const char ch) {
		size_t result = SIZE_MAX;
		if((ch >= '0') && (ch <= '9')) {
			result = ch - '0';
		} else if((ch >= 'A') && (ch <= 'F')) {
			result = ch - 'A' + 10u;
		}
		return result;
	}

};

} // namespace jesd3c