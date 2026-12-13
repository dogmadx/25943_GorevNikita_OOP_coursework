#pragma once

#include "domain/Ingredient.hpp"

#include <QString>

namespace planner {
    namespace ui {
        inline QString unitLabel(domain::Measure measure) {
            switch (measure) {
                case domain::Measure::Grams: return QStringLiteral("г");
                case domain::Measure::Milliliters: return QStringLiteral("мл");
                case domain::Measure::Pieces: return QStringLiteral("шт.");
            }
            return {};
        }
    }
}
