#pragma once

#include "../../domain/Recipe.hpp"

namespace planner {
    namespace app {
        namespace sorting {
            class IRecipeSortStrategy {
            public:
                virtual ~IRecipeSortStrategy() = default;
                virtual bool comesBefore(const domain::Recipe& first,
                                         const domain::Recipe& second) const = 0;
            };
        }
    }
}
