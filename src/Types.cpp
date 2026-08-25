#include "Types.h"
#include <ctime>
#include <sstream>
#include <iomanip>

DateTime DateTime::now() {
    DateTime dt; dt.epochSeconds = std::time(nullptr); return dt;
}

std::string DateTime::toString() const {
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &epochSeconds);
#else
    localtime_r(&epochSeconds, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}
