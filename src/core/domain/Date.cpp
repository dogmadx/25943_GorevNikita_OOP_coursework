#include "Date.hpp"

#include <charconv>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <system_error>

namespace planner {
    namespace domain {
        namespace {
            struct DateParts {
                int year;
                int month;
                int day;
            };

            int parseDatePart(std::string_view part) {
                int value = 0;
                const char* end = part.data() + part.size();
                const auto result = std::from_chars(part.data(), end, value);
                if (result.ec != std::errc{} || result.ptr != end) {
                    return 0;
                }
                return value;
            }

            int daysInMonth(int year, int month) {
                constexpr int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
                const bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
                if (month == 2 && leapYear) {
                    return 29;
                }
                return days[month - 1];
            }

            std::optional<DateParts> parseDate(std::string_view date) {
                if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
                    return std::nullopt;
                }

                const int year = parseDatePart(date.substr(0, 4));
                const int month = parseDatePart(date.substr(5, 2));
                const int day = parseDatePart(date.substr(8, 2));
                if (year < 1 || month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month)) {
                    return std::nullopt;
                }
                return DateParts{year, month, day};
            }
        }

        bool isValidDate(std::string_view date) {
            return parseDate(date).has_value();
        }

        std::string getWeekEnd(std::string_view weekStart) {
            auto date = parseDate(weekStart);
            if (!date) {
                throw std::invalid_argument("Invalid week start date");
            }

            // count days from the first monday
            const int years = date->year - 1;
            int days = years * 365 + years / 4 - years / 100 + years / 400 + date->day - 1;
            for (int month = 1; month < date->month; ++month) {
                days += daysInMonth(date->year, month);
            }
            if (days % 7 != 0) {
                throw std::invalid_argument("Week must start on Monday");
            }

            date->day += 6;
            const int monthLength = daysInMonth(date->year, date->month);
            if (date->day > monthLength) {
                date->day -= monthLength;
                ++date->month;
                if (date->month > 12) {
                    date->month = 1;
                    ++date->year;
                }
            }
            if (date->year > 9999) {
                throw std::invalid_argument("Week ends outside the supported date range");
            }

            char text[11];
            std::snprintf(text, sizeof(text), "%04d-%02d-%02d", date->year, date->month, date->day);
            return text;
        }
    }
}
