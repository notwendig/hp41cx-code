#pragma once
#include "NewTPeriphery.h"
#include <array>
#include <deque>
#include <functional>
#include <mutex>
#include <vector>

namespace NEWT
{
class NewTPrinter : public NewTPeriphery
{
  public:
	using Line = std::array<uint8_t, 168>;
	NewTPrinter();
	const Register &get(address_t) override;
	void set(address_t, const Register &) override
	{
	}
	bool ropc(bool &end, unsigned instruction, Register &data) override;
	void setOutput(std::function<void(const Line &)> output);
	void setMode(unsigned mode);
	void setKey(bool advance, bool pressed);

  private:
	void write(uint8_t byte);
	void flush(bool right);
	void addCharacter(unsigned character);
	Register result_;
	unsigned status_ = 0x300, mode_ = 0, count_ = 0;
	std::deque<std::vector<uint8_t>> buffer_;
	std::function<void(const Line &)> output_;
	std::recursive_mutex mutex_;
};
} // namespace NEWT
