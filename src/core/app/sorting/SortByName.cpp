#include "SortByName.hpp"

namespace planner {
    namespace app {
        namespace sorting {
            bool SortByName::comesBefore(const domain::Recipe& first,
                                         const domain::Recipe& second) const {
                return first.getName() < second.getName();
            }
        }
    }
}
