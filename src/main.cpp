#include <cstdio>
#include <stdint.h>
#include <string>
#include <cstring>

#include "Reader.h"

struct DummyConsumer : public jesd3c::Reader::Listener {

	void document_start() override {
		printf("-> document_start()\n");
	}

	void document_stop(const jesd3c::Checksum_t checksum) override {
		printf("-> document_stop(0x%04X)\n", checksum);
	}
	void document_failure() override {
		printf("-> document_failure()\n");
	}

	void field_design_spec(const std::string& val) override {
		printf("-> field_design_spec('%s')\n", val.c_str());
	}

	void field_note(const std::string& val) override {
		printf("-> field_note('%s')\n", val.c_str());
	}

	void field_device_def(const std::string& val) override {
		printf("-> field_device_def('%s')\n", val.c_str());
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

	void field_fuse_list(jesd3c::UInteger_t addr, const jesd3c::BitList_t& val) override {
		printf("-> field_fuse_list(0x%X / %d) ", addr, addr);
		print_bin_list(val);
	}

	void field_fuse_checksum(const jesd3c::Checksum_t checksum) override {
		printf("-> field_fuse_checksum(0x%04X)\n", checksum);
	}

	void field_fuse_electric(const jesd3c::BitList_t& val) override {
		printf("-> field_fuse_electric(bin) '");
		print_bin_list(val);
	}

	void field_fuse_electric(const jesd3c::HexList_t& val) override {
		printf("-> field_fuse_electric(hex) '");
		print_hex_list(val);
	}

	void field_user_data(const jesd3c::BitList_t& val) override {
		printf("-> field_user_data(bin) '");
		print_bin_list(val);
	}

	void field_user_data(const jesd3c::HexList_t& val) override {
		printf("-> field_user_data(hex) '");
		print_hex_list(val);
	}

	void field_user_data(const jesd3c::String_t& val) override {
		printf("-> field_user_data('%s')\n", val.c_str());
	}


	void field_reserved(const std::string& field_name, const std::string& body) override {
		printf("-> field_reserved('%s' '%s')\n", field_name.c_str(), body.c_str());
	}

	void field_unknown(const std::string& field_name, const std::string& body) override {
		printf("-> field_unknown('%s' '%s')\n", field_name.c_str(), body.c_str());
	}

private:

	static void print_bin_list(const jesd3c::BitList_t& val) {
		for(const auto bit: val) {
			printf("%c", bit ? '1' : '0');
		}
		printf("'\n");
	}

	static void print_hex_list(const jesd3c::HexList_t& val) {
		static const char HEX_DIGITS[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};
		for(const auto hex: val) {
			printf("%c", HEX_DIGITS[hex & 0xF]);
		}
		printf("'\n");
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
