#pragma once

#include <cstdint>
#include <string>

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