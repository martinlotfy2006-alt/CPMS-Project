#pragma once
// A self-running, narrated demo. It uses its OWN in-memory objects, so it never touches saved data.
#include <ostream>

namespace cpms {
void runDemo(std::ostream& out);
}
