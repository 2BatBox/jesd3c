#include <cstdio>
#include <stdint.h>
#include <string>
#include <cstring>

#include "Tokenizer.h"

const char* input = "\u0002JESD3-C parser fixture\n"
                    "Synthetic PLD - syntax test*NCompactNote*\n"
                    " NFormatted note\n"
                    "second line\n"
                    "third line\n"
                    "fourth line*QF19* \n"
                    "QF19*QP20*\n"
                    " QP20*QV2* QV2*J1 0*\n"
                    " J1 0*F1*L0 10110001010101100*\n"
                    " L0000\n"
                    " 1011 0001\n"
                    " 0101 0110\n"
                    " 0 *C00FD*\n"
                    " C00FD*E11001010*\n"
                    " E11001010*EHCA*\n"
                    " EHCA*U1000001*\n"
                    " U1000001*UAA*\n"
                    " UAA*UH41*\n"
                    " UH41*G0*\n"
                    " G0*A25*\n"
                    " A25*APD25*\n"
                    " APD25*X0*\n"
                    " P 1\n"
                    "2 \n"
                    " 3 4\n"
                    "5 \n"
                    " 6 7\n"
                    "8 \n"
                    " 9 10\n"
                    "11 \n"
                    " 12 13\n"
                    "14 \n"
                    " 15 16\n"
                    "17 \n"
                    " 18 19\n"
                    "20*V1 0101010101HHZZFFXX01*\n"
                    " V0002 \n"
                    " 0101010101HHZZFFXX01*S01010101010101010101*R1234ABCD*T10*\n"
                    " S01010101010101010101*\n"
                    " R1234ABCD*\n"
                    " T10*\u00037BCA";

const char* in2 = "*1\n"
                  "\u0002*QF8*F0*L0 10000001*C0081*\n"
                  "\u0003055D";

struct EventConsumer {

	virtual ~EventConsumer() {};

	virtual void document_start() = 0;
	virtual void document_stop(uint16_t checksum) = 0;
	virtual void document_failure(size_t offset, const char* message) = 0;

	virtual void field_design_spec(const std::string& body) = 0; // See 5.1 Design specification.
	virtual void field_note(const std::string& body) = 0; // See 5.2 Note.
	virtual void field_device_def(const std::string& body) = 0; // See 5.3 Device definition.
	virtual void field_device_fuses(uint32_t val) = 0; // See 5.4 Values.
	virtual void field_device_pins(uint32_t val) = 0; // See 5.4 Values.
	virtual void field_device_vectors(uint32_t val) = 0; // See 5.4 Values.
};

struct DummyConsumer : public EventConsumer {

	void document_start() {
		printf("document_start()\n");
	}

	void document_stop(uint16_t checksum) {
		printf("document_stop(%04x)\n", checksum);
	}
	void document_failure(size_t offset, const char* message) {
		printf("document_failure(offset=%zu message='%s')\n", offset, message);
	}

	void field_design_spec(const std::string& body) {
		printf("field_design_spec('%s')\n", body.c_str());
	}

	void field_note(const std::string& body) {
		printf("field_note('%s')\n", body.c_str());
	}

	void field_device_def(const std::string& body) {
		printf("field_device_def('%s')\n", body.c_str());
	}

	void field_device_fuses(const uint32_t val) {
		printf("field_device_fuses(%d)\n", val);
	}

	void field_device_pins(const uint32_t val) {
		printf("field_device_pins(%d)\n", val);
	}

	void field_device_vectors(const uint32_t val) {
		printf("field_device_vectors(%d)\n", val);
	}

};

int main() {

//	std::string buffer(input);

	Tokenizer tknz(input, strlen(input));

	while(tknz.token_read()) {
		printf("[%c:%c] '%s'\n", tknz.token_type(), tknz.field_type(), std::string(tknz.token_data(), tknz.token_data_len()).c_str());
	}

//	DummyConsumer dummy;
//	Reader reader(buffer, dummy);
//	reader.parse();
	return 0;
}
