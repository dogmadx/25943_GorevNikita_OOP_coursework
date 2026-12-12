#include "SortByCookingTime.hpp"

namespace planner {
    namespace app {
        namespace sorting {
            bool SortByCookingTime::comesBefore(const domain::Recipe& first,
                                                const domain::Recipe& second) const {
                return first.getCookingTimeMinutes() < second.getCookingTimeMinutes();
            }
        }
    }
}
