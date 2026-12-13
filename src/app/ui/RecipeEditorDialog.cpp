#include "RecipeEditorDialog.hpp"
#include "UiText.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <cmath>
#include <exception>
#include <limits>
#include <utility>
#include <vector>

namespace planner {
    namespace ui {
        RecipeEditorDialog::RecipeEditorDialog(int recipeId, const std::optional<domain::Recipe>& existing,
                                               QWidget* parent)
            : QDialog(parent), recipeId(recipeId), name(new QLineEdit(this)), servings(new QSpinBox(this)),
              cookingTime(new QSpinBox(this)), ingredients(new QTableWidget(0, 3, this)),
              instructions(new QPlainTextEdit(this)) {
            setWindowTitle(existing ? QStringLiteral("Редактировать рецепт") : QStringLiteral("Новый рецепт"));
            resize(560, 480);
            name->setPlaceholderText(QStringLiteral("Например, карбонара"));
            servings->setRange(1, std::numeric_limits<int>::max());
            servings->setValue(2);
            cookingTime->setRange(0, std::numeric_limits<int>::max());
            cookingTime->setSuffix(QStringLiteral(" мин"));
            instructions->setPlaceholderText(QStringLiteral("Как приготовить блюдо"));

            ingredients->setHorizontalHeaderLabels(
                {QStringLiteral("Ингредиент"), QStringLiteral("Количество"), QStringLiteral("Ед.")});
            ingredients->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
            ingredients->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
            ingredients->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
            ingredients->setSelectionBehavior(QAbstractItemView::SelectRows);
            ingredients->setSelectionMode(QAbstractItemView::SingleSelection);

            if (existing) {
                name->setText(QString::fromStdString(existing->getName()));
                servings->setValue(existing->getServings());
                cookingTime->setValue(existing->getCookingTimeMinutes());
                instructions->setPlainText(QString::fromStdString(existing->getInstructions()));
                for (const auto& ingredient : existing->getIngredients()) {
                    appendIngredient(ingredient);
                }
            }

            auto* form = new QFormLayout;
            form->addRow(QStringLiteral("Название"), name);
            form->addRow(QStringLiteral("Порции"), servings);
            form->addRow(QStringLiteral("Время приготовления"), cookingTime);

            auto* add = new QPushButton(QStringLiteral("Добавить ингредиент"), this);
            auto* remove = new QPushButton(QStringLiteral("Убрать строку"), this);
            auto* ingredientActions = new QHBoxLayout;
            ingredientActions->addWidget(add);
            ingredientActions->addWidget(remove);
            ingredientActions->addStretch();
            connect(add, &QPushButton::clicked, this, [this] {
                appendIngredient({"", 100, domain::Measure::Grams});
                const int row = ingredients->rowCount() - 1;
                ingredients->setCurrentCell(row, 0);
                ingredients->editItem(ingredients->item(row, 0));
            });
            connect(remove, &QPushButton::clicked, this, [this] {
                if (ingredients->currentRow() >= 0) {
                    ingredients->removeRow(ingredients->currentRow());
                }
            });

            auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
            buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("Сохранить"));
            buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
            connect(buttons, &QDialogButtonBox::accepted, this, &RecipeEditorDialog::saveRecipe);
            connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

            auto* layout = new QVBoxLayout(this);
            layout->addLayout(form);
            layout->addLayout(ingredientActions);
            layout->addWidget(ingredients, 2);
            layout->addWidget(instructions, 1);
            layout->addWidget(buttons);
            name->setFocus();
        }

        void RecipeEditorDialog::appendIngredient(const domain::Ingredient& ingredient) {
            const int row = ingredients->rowCount();
            ingredients->insertRow(row);
            ingredients->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(ingredient.name)));
            const auto amount = QLocale::c().toString(ingredient.amount, 'g', QLocale::FloatingPointShortest);
            ingredients->setItem(row, 1, new QTableWidgetItem(amount));

            auto* unit = new QComboBox(ingredients);
            for (const auto measure : {domain::Measure::Grams, domain::Measure::Milliliters,
                                       domain::Measure::Pieces}) {
                unit->addItem(unitLabel(measure), static_cast<int>(measure));
            }
            unit->setCurrentIndex(unit->findData(static_cast<int>(ingredient.measure)));
            ingredients->setCellWidget(row, 2, unit);
        }

        void RecipeEditorDialog::saveRecipe() {
            const auto title = name->text().trimmed();
            if (title.isEmpty()) {
                QMessageBox::warning(this, windowTitle(), QStringLiteral("Введите название рецепта."));
                return;
            }

            std::vector<domain::Ingredient> items;
            for (int row = 0; row < ingredients->rowCount(); ++row) {
                const auto ingredientName = ingredients->item(row, 0)->text().trimmed();
                auto amountText = ingredients->item(row, 1)->text().trimmed();
                // accept either decimal separator
                amountText.replace(',', '.');
                bool ok = false;
                const double amount = amountText.toDouble(&ok);
                const auto* unit = qobject_cast<QComboBox*>(ingredients->cellWidget(row, 2));
                if (ingredientName.isEmpty() || !ok || !std::isfinite(amount) || amount <= 0 ||
                    unit->currentIndex() < 0) {
                    QMessageBox::warning(this, windowTitle(),
                        QStringLiteral("Проверьте название, количество и единицу в строке %1.").arg(row + 1));
                    return;
                }
                items.push_back({ingredientName.toStdString(), amount,
                                 static_cast<domain::Measure>(unit->currentData().toInt())});
            }

            try {
                recipe.emplace(recipeId, title.toStdString(), servings->value(), cookingTime->value(),
                               std::move(items), instructions->toPlainText().toStdString());
                accept();
            } catch (const std::exception& error) {
                QMessageBox::warning(this, windowTitle(), QString::fromUtf8(error.what()));
            }
        }

        const domain::Recipe& RecipeEditorDialog::getRecipe() const {
            return recipe.value();
        }
    }
}
