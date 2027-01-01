#include <cstdio>
#include <stdint.h>
#include <string>
#include <cstring>

#include "Reader.h"

struct DummyConsumer : public jesd3c::Reader::Listener {

	void document_start() override {
		printf("-> document_start()\n");
	}

	void document_stop(uint16_t checksum) override {
		printf("-> document_stop(0x%04X)\n", checksum);
	}
	void document_failure() override {
		printf("-> document_failure()\n");
	}

	void field_design_spec(const std::string& body) override {
		printf("-> field_design_spec('%s')\n", body.c_str());
	}

	void field_note(const std::string& body) override {
		printf("-> field_note('%s')\n", body.c_str());
	}

	void field_device_def(const std::string& body) override {
		printf("-> field_device_def('%s')\n", body.c_str());
	}

	void field_value_fuses(const jesd3c::UInteger_t val) override {
		printf("-> field_value_fuses(%d)\n", val);
	}

	void field_value_pins(const jesd3c::UInteger_t val) override {
		printf("-> field_value_pins(%d)\n", val);
	}

	void field_value_vectors(const jesd3c::UInteger_t val) override {
		printf("-> field_value_vectors(%d)\n", val);
	}

	void field_fuse_default(const jesd3c::Bit_t val) override {
		printf("-> field_fuse_default(%d)\n", val);
	}

	void field_reserved(const std::string& field_name, const std::string& body) override {
		printf("-> field_reserved('%s' '%s')\n", field_name.c_str(), body.c_str());
	}

	void field_unknown(const std::string& field_name, const std::string& body) override {
		printf("-> field_unknown('%s' '%s')\n", field_name.c_str(), body.c_str());
	}

};

static bool file_load(const char* const file_name, std::string& buf) {
	constexpr size_t BUF_SIZE = 1024u;
	char read_buf [BUF_SIZE];

	FILE* fd = fopen(file_name, "r");
	const bool result = (fd != nullptr);
	if(result) {
		size_t read_bytes = fread(read_buf, 1u, BUF_SIZE, fd);
		while (read_bytes) {
			buf.append(read_buf, read_bytes);
			read_bytes = fread(read_buf, 1u, BUF_SIZE, fd);
		}
	} else {
		const int err = errno;
		fprintf(stderr, "fopen('%s') fails with error='%s'\n", file_name, strerror(err));
	}
	return result;
}

int main(int argc, char** argv) {

	if(argc < 2) {
		printf("usage: %s FILE_NAME\n", argv[0]);
		return EXIT_FAILURE;
	}

	std::string input;
	int result = EXIT_FAILURE;
	if(file_load(argv[1u], input)) {
		DummyConsumer dummy;
		jesd3c::Reader reader(input.c_str(), input.size(), dummy);
		if(reader.parse()) {
			result = EXIT_SUCCESS;
		}
	}

	return result;
}
