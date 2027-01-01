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

		virtual void field_design_spec(const jesd3c::String_t& body) = 0;

		virtual void field_note(const jesd3c::String_t& body) = 0;
		virtual void field_device_def(const jesd3c::String_t& body) = 0;
		virtual void field_value_fuses(jesd3c::UInteger_t val) = 0;
		virtual void field_value_pins(jesd3c::UInteger_t val) = 0;
		virtual void field_value_vectors(jesd3c::UInteger_t val) = 0;
		virtual void field_fuse_default(jesd3c::Bit_t val) = 0;

//		virtual void field_fuse_list(jesd3c::UInteger_t addr, const jesd3c::BitList_t& val) = 0;
//		virtual void field_fuse_checksum(jesd3c::Checksum_t checksum) = 0;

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

		bool result = wait_for_token(Tokenizer::TokenType::DOCUMENT_START) && _tknz.token_read();
		if(result) {
			_listener.document_start();
			result = field_acc(design_spec, Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
			if(result) {
				_listener.field_design_spec(design_spec);
				result = parse_field_list() && check_for_token(Tokenizer::TokenType::DOCUMENT_STOP) && _tknz.token_read() && read_checksum(doc_checksum);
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

//	FIELD_NOTE = 'N',           // See 5.2 Note (N).
//	FIELD_DEVICE_DEF = 'D',     // See 5.3 Device Definitition (D).
//	FIELD_VALUE_FUSES = 'f',    // See 5.4 Values (QF, QP, QV).
//	FIELD_VALUE_PINS = 'p',     // See 5.4 Values (QF, QP, QV).
//	FIELD_VALUE_VECTORS = 'q',  // See 5.4 Values (QF, QP, QV).
//
//	FIELD_FUSE_DEFAULT = 'F',   // See 6.2 Fuse Default State (F).
//	FIELD_FUSE_LIST = 'L',      // See 6.3 Fuse List (L).
//	FIELD_FUSE_CHECKSUM = 'C',  // See 6.4 Fuse Checksum (C).
//	FIELD_FUSE_ELEC_BIN = 'E',  // See 6.5 Electrical Fuse Data (E, EH).
//	FIELD_FUSE_ELEC_HEX = 'e',  // See 6.5 Electrical Fuse Data (E, EH).
//	FIELD_USER_DATA_BIN = 'U',  // See 6.6 User Data (U, UA, UH).
//	FIELD_USER_DATA_TXT = 'a',  // See 6.6 User Data (U, UA, UH).
//	FIELD_USER_DATA_HEX = 'h',  // See 6.6 User Data (U, UA, UH).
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
		bool result = true;
		std::string body;
		UInteger_t integer;
		Bit_t bit;

		while(_tknz.token_type() == Tokenizer::TokenType::FIELD_START) {
			std::string field_name(_tknz.token_data(), _tknz.token_data_len());
			_tknz.token_read();

			switch(_tknz.field_type()) {
				case FieldType::FIELD_NOTE:
					result = field_acc(body, Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					_listener.field_note(body);
					break;

				case FieldType::FIELD_DEVICE_DEF:
					result = field_acc(body, Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					_listener.field_device_def(body);
					break;

				case FieldType::FIELD_VALUE_FUSES:
					result = read_num_dec(integer) && _tknz.token_read() && check_for_token(Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					_listener.field_value_fuses(integer);
					break;

				case FieldType::FIELD_VALUE_PINS:
					result = read_num_dec(integer) && _tknz.token_read() && check_for_token(Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					_listener.field_value_pins(integer);
					break;

				case FieldType::FIELD_VALUE_VECTORS:
					result = read_num_dec(integer) && _tknz.token_read() && check_for_token(Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					_listener.field_value_vectors(integer);
					break;

				case FieldType::FIELD_FUSE_DEFAULT:
					result = read_bit(bit) && _tknz.token_read() && check_for_token(Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					_listener.field_fuse_default(integer);
					break;



				case FieldType::FIELD_RESERVED:
					result = field_acc(body, Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					_listener.field_reserved(field_name, body);
					break;

				case FieldType::FIELD_UNKNOWN:
					result = field_acc(body, Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					_listener.field_unknown(field_name, body);
					break;

				default:
					// TODO:
					result = field_acc(body, Tokenizer::TokenType::FIELD_STOP) && _tknz.token_read();
					break;
			}


		}
		return result;
	}

	bool wait_for_token(const Tokenizer::TokenType type) {
		while((_tknz.token_type() != type) && _tknz.token_read());
		const bool result = (_tknz.token_type() == type);
		if(not result) {
			fprintf(stderr, "Line %zu : TokenType '%s' is missed!\n", _tknz.line(), Tokenizer::token_type_name(type));
		}
		return result;
	}

	bool check_for_token(const Tokenizer::TokenType type) const {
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

	bool field_acc(std::string& body, const Tokenizer::TokenType term) {
		while(_tknz.token_type() != term) {
			body.append(_tknz.token_data(), _tknz.token_data_len());
			if(not _tknz.token_read()) {
				break;
			}
		}
		return _tknz.token_type() == term;
	}

	bool read_bit(Bit_t& val) const {
		bool result =
			check_for_token(Tokenizer::TokenType::NUMBER) &&
			(_tknz.token_data_len() == 1u) &&
			((_tknz.token_data()[0] == '0') || (_tknz.token_data()[0] == '1'));
		if(result) {
			val = (_tknz.token_data()[0] == '1');
		} else {
			fprintf(stderr, "Line %zu : Bit '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	bool read_num_dec(UInteger_t& val) const {
		bool result = check_for_token(Tokenizer::TokenType::NUMBER) && load_unsigned_integer<10>(_tknz.token_data(), _tknz.token_data_len(), val);
		if(not result) {
			fprintf(stderr, "Line %zu : Decimal number '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	bool read_checksum(Checksum_t& val) const {
		bool result = check_for_token(Tokenizer::TokenType::NUMBER) && load_checksum(_tknz.token_data(), _tknz.token_data_len(), val);
		if(not result) {
			fprintf(stderr, "Line %zu : Checksum '%.*s' parsing failure!\n", _tknz.line(), static_cast<int>(_tknz.token_data_len()), _tknz.token_data());
		}
		return result;
	}

	template <unsigned BASE, typename std::enable_if<((BASE > 2) && (BASE < 16)), int>::type = 0>
	static bool load_unsigned_integer(const char* str, size_t str_len, UInteger_t& val) {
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

	static bool load_checksum(const char* str, size_t str_len, uint16_t& value) {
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
		} else if((ch >= 'a') && (ch <= 'f')) {
			result = ch - 'a' + 10u;
		} else if((ch >= 'A') && (ch <= 'F')) {
			result = ch - 'A' + 10u;
		}
		return result;
	}

};

} // namespace jesd3c