//
// timing.hpp
// Part of gbc_dock. A system that reads and writes from Game Boy cartridges
//
// This file stores the implementations for the bus abstraction layer
//
// Implemented by Kehinde Adeoso
//
#pragma once
#include <Arduino.h>

namespace timing {
	inline void waitAccessTime() {
		delayMicroseconds(2);
	}


	inline void waitMicroseconds(const unsigned int us) {
		delayMicroseconds(us);
	}
}
