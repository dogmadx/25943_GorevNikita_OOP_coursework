#pragma once

#include "IRecipeSortStrategy.hpp"

namespace planner {
    namespace app {
        namespace sorting {
            class SortByName : public IRecipeSortStrategy {
            public:
                bool comesBefore(const domain::Recipe& first,
                                 const domain::Recipe& second) const override;
            };
        }
    }
}
