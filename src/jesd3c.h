#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jesd3c {

using Checksum_t = uint16_t;
using UInteger_t = uint32_t;
using Bit_t = bool;
using Hex_t = uint8_t;
using BitList_t = std::vector<Bit_t>;
using HexList_t = std::vector<Hex_t>;
using String_t = std::string;

static constexpr char DOCUMENT_START = 0x02;
static constexpr char DOCUMENT_STOP = 0x03;
static constexpr char FIELD_TERMINATOR = '*';
static constexpr Bit_t BIT_LOW = false;
static constexpr Bit_t BIT_HIGH = true;

enum FieldType : char {
	FIELD_RESERVED = '#',       // See 4.1 General Field Syntax.
	FIELD_UNKNOWN = '?',        // See 4.1 General Field Syntax.

	FIELD_NOTE = 'N',           // See 5.2 Note (N).
	FIELD_DEVICE_DEF = 'D',     // See 5.3 Device Definitition (D).
	FIELD_VALUE_FUSES = 'f',    // See 5.4 Values (QF, QP, QV).
	FIELD_VALUE_PINS = 'p',     // See 5.4 Values (QF, QP, QV).
	FIELD_VALUE_VECTORS = 'q',  // See 5.4 Values (QF, QP, QV).

	FIELD_FUSE_DEFAULT = 'F',   // See 6.2 Fuse Default State (F).
	FIELD_FUSE_LIST = 'L',      // See 6.3 Fuse List (L).
	FIELD_FUSE_CHECKSUM = 'C',  // See 6.4 Fuse Checksum (C).
	FIELD_FUSE_ELEC_BIN = 'E',  // See 6.5 Electrical Fuse Data (E, EH).
	FIELD_FUSE_ELEC_HEX = 'e',  // See 6.5 Electrical Fuse Data (E, EH).
	FIELD_USER_DATA_BIN = 'U',  // See 6.6 User Data (U, UA, UH).
	FIELD_USER_DATA_TXT = 'a',  // See 6.6 User Data (U, UA, UH).
	FIELD_USER_DATA_HEX = 'h',  // See 6.6 User Data (U, UA, UH).
	FIELD_DEVICE_ID = 'J',      // See 6.7 Device Identification. (J).

	FIELD_TEST_DEFAULT = 'X',   // See 7.2 Default Test Condition. (X).
	FIELD_TEST_VECTOR = 'V',    // See 7.3 Test Vector. (V).
	FIELD_TEST_PIN = 'P',       // See 7.4 Pin Sequence. (P).

	FIELD_FUSE_SECURITY = 'G',  // See 8.1 Security Fuse (G).
	FIELD_SIG_INPUT = 'S',      // See 8.2 Signature analisys Test (S, R, T).
	FIELD_SIG_RESULT = 'R',     // See 8.2 Signature analisys Test (S, R, T).
	FIELD_SIG_CYCLES = 'T',     // See 8.2 Signature analisys Test (S, R, T).
	FIELD_ACCESS_TIME = 'A',    // See 8.3 Access Time (A).
};

} // namespace jesd3c