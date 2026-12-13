#include "MainWindow.hpp"
#include "RecipeEditorDialog.hpp"
#include "UiText.hpp"

#include "app/MealPlannerService.hpp"
#include "app/ShoppingListBuilder.hpp"
#include "app/sorting/SortByCookingTime.hpp"
#include "app/sorting/SortByName.hpp"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include <exception>
#include <limits>
#include <stdexcept>
#include <utility>

namespace planner {
    namespace ui {
        namespace {
            constexpr domain::MealType mealTypes[] = {
                domain::MealType::Breakfast, domain::MealType::Lunch, domain::MealType::Dinner
            };

            QDate mondayOf(QDate date) {
                return date.addDays(1 - date.dayOfWeek());
            }

            std::string isoDate(QDate date) {
                return date.toString(Qt::ISODate).toStdString();
            }

            QString weekLabel(QDate monday) {
                return QStringLiteral("%1 — %2").arg(monday.toString(QStringLiteral("dd.MM.yyyy")),
                                                      monday.addDays(6).toString(QStringLiteral("dd.MM.yyyy")));
            }

            void configureTable(QTableWidget* table) {
                table->setEditTriggers(QAbstractItemView::NoEditTriggers);
                table->setSelectionMode(QAbstractItemView::SingleSelection);
                table->setAlternatingRowColors(true);
            }

            void showError(QWidget* parent, const std::exception& error) {
                QMessageBox::warning(parent, QStringLiteral("Не удалось выполнить действие"),
                                      QString::fromUtf8(error.what()));
            }

            int nextRecipeId(const app::RecipeCatalog& catalog) {
                int id = 1;
                while (catalog.containsRecipe(id)) {
                    if (id == std::numeric_limits<int>::max()) {
                        throw std::overflow_error("No recipe IDs available");
                    }
                    ++id;
                }
                return id;
            }
        }

        MainWindow::MainWindow(const storage::IPlannerRepository& repository)
            : repository(repository), data(repository.load()), weekStart(mondayOf(QDate::currentDate())) {
            setWindowTitle(QStringLiteral("Планировщик питания"));
            resize(850, 590);
            setMinimumSize(650, 435);

            auto* tabs = new QTabWidget(this);
            tabs->addTab(makeRecipePage(), QStringLiteral("Рецепты"));
            tabs->addTab(makePlanPage(), QStringLiteral("План питания"));
            tabs->addTab(makeShoppingPage(), QStringLiteral("Список покупок"));
            setCentralWidget(tabs);

            refreshRecipes();
            refreshPlan();
            refreshShopping();
        }

        QWidget* MainWindow::makeRecipePage() {
            auto* page = new QWidget(this);
            search = new QLineEdit(page);
            search->setPlaceholderText(QStringLiteral("Поиск по названию"));
            search->setClearButtonEnabled(true);
            sorting = new QComboBox(page);
            sorting->addItems({QStringLiteral("По названию"), QStringLiteral("По времени")});
            auto* add = new QPushButton(QStringLiteral("Добавить рецепт"), page);
            auto* toolbar = new QHBoxLayout;
            toolbar->addWidget(search, 1);
            toolbar->addWidget(sorting);
            toolbar->addWidget(add);

            recipes = new QTableWidget(0, 3, page);
            configureTable(recipes);
            recipes->setSelectionBehavior(QAbstractItemView::SelectRows);
            recipes->verticalHeader()->hide();
            recipes->setHorizontalHeaderLabels(
                {QStringLiteral("Рецепт"), QStringLiteral("Порции"), QStringLiteral("Время, мин")});
            recipes->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
            recipes->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
            recipes->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

            editRecipeButton = new QPushButton(QStringLiteral("Редактировать"), page);
            removeRecipeButton = new QPushButton(QStringLiteral("Удалить"), page);
            editRecipeButton->setEnabled(false);
            removeRecipeButton->setEnabled(false);
            auto* actions = new QHBoxLayout;
            actions->addWidget(editRecipeButton);
            actions->addWidget(removeRecipeButton);
            actions->addStretch();

            connect(search, &QLineEdit::textChanged, this, &MainWindow::refreshRecipes);
            connect(sorting, &QComboBox::currentIndexChanged, this, &MainWindow::refreshRecipes);
            connect(add, &QPushButton::clicked, this, [this] { editRecipe(std::nullopt); });
            connect(editRecipeButton, &QPushButton::clicked, this, [this] { editRecipe(selectedRecipeId()); });
            connect(removeRecipeButton, &QPushButton::clicked, this, &MainWindow::removeRecipe);
            connect(recipes, &QTableWidget::cellDoubleClicked, this, [this] { editRecipe(selectedRecipeId()); });
            connect(recipes, &QTableWidget::itemSelectionChanged, this, [this] {
                const bool selected = selectedRecipeId().has_value();
                editRecipeButton->setEnabled(selected);
                removeRecipeButton->setEnabled(selected);
            });

            auto* layout = new QVBoxLayout(page);
            layout->addLayout(toolbar);
            layout->addWidget(recipes, 1);
            layout->addLayout(actions);
            return page;
        }

        QWidget* MainWindow::makePlanPage() {
            auto* page = new QWidget(this);
            auto* previous = new QPushButton(QStringLiteral("‹"), page);
            auto* next = new QPushButton(QStringLiteral("›"), page);
            auto* current = new QPushButton(QStringLiteral("Текущая неделя"), page);
            previous->setAccessibleName(QStringLiteral("Предыдущая неделя"));
            next->setAccessibleName(QStringLiteral("Следующая неделя"));
            planWeek = new QLabel(page);
            auto* toolbar = new QHBoxLayout;
            toolbar->addWidget(previous);
            toolbar->addWidget(next);
            toolbar->addWidget(planWeek);
            toolbar->addStretch();
            toolbar->addWidget(current);

            meals = new QTableWidget(7, 3, page);
            configureTable(meals);
            meals->setHorizontalHeaderLabels(
                {QStringLiteral("Завтрак"), QStringLiteral("Обед"), QStringLiteral("Ужин")});
            meals->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
            meals->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);

            auto* edit = new QPushButton(QStringLiteral("Поставить блюдо"), page);
            clearMealButton = new QPushButton(QStringLiteral("Убрать из меню"), page);
            clearMealButton->setEnabled(false);
            auto* actions = new QHBoxLayout;
            actions->addWidget(edit);
            actions->addWidget(clearMealButton);
            actions->addStretch();

            connect(previous, &QPushButton::clicked, this, [this] { setWeek(weekStart.addDays(-7)); });
            connect(next, &QPushButton::clicked, this, [this] { setWeek(weekStart.addDays(7)); });
            connect(current, &QPushButton::clicked, this, [this] { setWeek(QDate::currentDate()); });
            connect(edit, &QPushButton::clicked, this, [this] {
                editMeal(meals->currentRow(), meals->currentColumn());
            });
            connect(meals, &QTableWidget::cellDoubleClicked, this, &MainWindow::editMeal);
            connect(clearMealButton, &QPushButton::clicked, this, &MainWindow::clearMeal);
            connect(meals, &QTableWidget::currentCellChanged, this, [this] {
                const auto* item = meals->currentItem();
                clearMealButton->setEnabled(item && item->data(Qt::UserRole).isValid());
            });

            auto* layout = new QVBoxLayout(page);
            layout->addLayout(toolbar);
            layout->addWidget(meals, 1);
            layout->addLayout(actions);
            return page;
        }

        QWidget* MainWindow::makeShoppingPage() {
            auto* page = new QWidget(this);
            shoppingWeek = new QLabel(page);
            shoppingEmpty = new QLabel(QStringLiteral("На эту неделю пока ничего не запланировано."), page);
            shopping = new QTableWidget(0, 3, page);
            configureTable(shopping);
            shopping->setSelectionBehavior(QAbstractItemView::SelectRows);
            shopping->verticalHeader()->hide();
            shopping->setHorizontalHeaderLabels(
                {QStringLiteral("Ингредиент"), QStringLiteral("Количество"), QStringLiteral("Ед.")});
            shopping->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
            shopping->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
            shopping->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

            auto* layout = new QVBoxLayout(page);
            layout->addWidget(shoppingWeek);
            layout->addWidget(shoppingEmpty);
            layout->addWidget(shopping, 1);
            return page;
        }

        void MainWindow::refreshRecipes() {
            const auto selected = selectedRecipeId();
            const app::sorting::SortByName byName;
            const app::sorting::SortByCookingTime byTime;
            const app::sorting::IRecipeSortStrategy* strategy = &byName;
            if (sorting->currentIndex() == 1) {
                strategy = &byTime;
            }
            const auto result = data.catalog.findRecipes(search->text().trimmed().toStdString(), *strategy);
            recipes->setRowCount(0);
            recipes->setRowCount(static_cast<int>(result.size()));
            int row = 0;
            for (const auto& recipe : result) {
                auto* name = new QTableWidgetItem(QString::fromStdString(recipe.getName()));
                name->setData(Qt::UserRole, recipe.getId());
                recipes->setItem(row, 0, name);
                recipes->setItem(row, 1, new QTableWidgetItem(QString::number(recipe.getServings())));
                recipes->setItem(row, 2, new QTableWidgetItem(QString::number(recipe.getCookingTimeMinutes())));
                ++row;
            }
            if (selected) {
                for (int index = 0; index < recipes->rowCount(); ++index) {
                    if (recipes->item(index, 0)->data(Qt::UserRole).toInt() == *selected) {
                        recipes->setCurrentCell(index, 0);
                        break;
                    }
                }
            }
        }

        void MainWindow::refreshPlan() {
            planWeek->setText(weekLabel(weekStart));
            const QLocale locale(QLocale::Russian);
            for (int row = 0; row < 7; ++row) {
                const QDate date = weekStart.addDays(row);
                const auto header = locale.toString(date, QStringLiteral("ddd dd.MM"));
                meals->setVerticalHeaderItem(row, new QTableWidgetItem(header));
                for (int column = 0; column < 3; ++column) {
                    const auto entry = data.plan.getEntry(isoDate(date), mealTypes[column]);
                    auto* item = new QTableWidgetItem(QStringLiteral("—"));
                    item->setTextAlignment(Qt::AlignCenter);
                    if (entry) {
                        const auto recipe = data.catalog.getRecipe(entry->recipeId);
                        const auto title = recipe ? QString::fromStdString(recipe->getName())
                                                  : QStringLiteral("Рецепт недоступен");
                        item->setText(QStringLiteral("%1\n%2 порц.").arg(title).arg(entry->servings));
                        item->setData(Qt::UserRole, entry->recipeId);
                    }
                    meals->setItem(row, column, item);
                }
            }
            if (!meals->currentItem()) {
                meals->setCurrentCell(0, 0);
            }
            const auto* item = meals->currentItem();
            clearMealButton->setEnabled(item && item->data(Qt::UserRole).isValid());
        }

        void MainWindow::refreshShopping() {
            shoppingWeek->setText(weekLabel(weekStart));
            shopping->setRowCount(0);
            try {
                const app::ShoppingListBuilder builder;
                const auto list = builder.build(data.plan, data.catalog, isoDate(weekStart),
                                                isoDate(weekStart.addDays(6)));
                shoppingEmpty->setText(QStringLiteral("В меню этой недели пока нет ингредиентов для покупок."));
                shoppingEmpty->setVisible(list.empty());
                shopping->setRowCount(static_cast<int>(list.size()));
                const QLocale locale(QLocale::Russian);
                int row = 0;
                for (const auto& item : list) {
                    shopping->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(item.name)));
                    shopping->setItem(row, 1, new QTableWidgetItem(locale.toString(item.amount, 'g', 12)));
                    shopping->setItem(row, 2, new QTableWidgetItem(unitLabel(item.measure)));
                    ++row;
                }
            } catch (const std::exception& error) {
                shoppingEmpty->setText(QStringLiteral("Не удалось собрать список. %1")
                                       .arg(QString::fromUtf8(error.what())));
                shoppingEmpty->show();
            }
        }

        void MainWindow::setWeek(QDate date) {
            const QDate monday = mondayOf(date);
            if (!monday.isValid() || monday.year() < 1 || monday.addDays(6).year() > 9999) {
                return;
            }
            weekStart = monday;
            refreshPlan();
            refreshShopping();
        }

        std::optional<int> MainWindow::selectedRecipeId() const {
            if (recipes->selectedItems().isEmpty()) {
                return std::nullopt;
            }
            const auto* item = recipes->item(recipes->currentRow(), 0);
            if (!item) {
                return std::nullopt;
            }
            return item->data(Qt::UserRole).toInt();
        }

        void MainWindow::editRecipe(std::optional<int> id) {
            try {
                const auto existing = id ? data.catalog.getRecipe(*id) : std::nullopt;
                RecipeEditorDialog dialog(id ? *id : nextRecipeId(data.catalog), existing, this);
                if (dialog.exec() != QDialog::Accepted) {
                    return;
                }

                const auto& recipe = dialog.getRecipe();
                auto updated = data.catalog;
                const bool changed = id ? updated.updateRecipe(recipe) : updated.addRecipe(recipe);
                if (!changed) {
                    throw std::logic_error("Could not save this recipe ID");
                }
                repository.saveRecipe(recipe);
                data.catalog = std::move(updated);
                if (!id) {
                    search->clear();
                }
                refreshRecipes();
                refreshPlan();
                refreshShopping();
                statusBar()->showMessage(QStringLiteral("Рецепт сохранён"), 2500);
            } catch (const std::exception& error) {
                showError(this, error);
            }
        }

        void MainWindow::removeRecipe() {
            const auto id = selectedRecipeId();
            if (!id) {
                return;
            }

            try {
                auto updated = data.catalog;
                app::MealPlannerService service(updated, data.plan);
                const auto result = service.removeRecipe(*id);
                if (result == app::RecipeRemovalResult::InUse) {
                    QMessageBox::information(this, QStringLiteral("Рецепт в меню"),
                        QStringLiteral("Сначала уберите рецепт из всех записей плана питания."));
                    return;
                }
                if (result != app::RecipeRemovalResult::Removed ||
                    QMessageBox::question(this, QStringLiteral("Удаление рецепта"),
                        QStringLiteral("Удалить выбранный рецепт?")) != QMessageBox::Yes) {
                    return;
                }
                repository.removeRecipe(*id);
                data.catalog = std::move(updated);
                refreshRecipes();
                statusBar()->showMessage(QStringLiteral("Рецепт удалён"), 2500);
            } catch (const std::exception& error) {
                showError(this, error);
            }
        }

        void MainWindow::editMeal(int row, int column) {
            if (row < 0 || column < 0) {
                return;
            }
            const app::sorting::SortByName byName;
            const auto choices = data.catalog.findRecipes("", byName);
            if (choices.empty()) {
                QMessageBox::information(this, QStringLiteral("План питания"),
                    QStringLiteral("Сначала добавьте рецепт на вкладке «Рецепты»."));
                return;
            }

            const std::string date = isoDate(weekStart.addDays(row));
            const auto meal = mealTypes[column];
            const auto existing = data.plan.getEntry(date, meal);

            QDialog dialog(this);
            dialog.setWindowTitle(QStringLiteral("Блюдо на %1")
                .arg(weekStart.addDays(row).toString(QStringLiteral("dd.MM.yyyy"))));
            auto* recipe = new QComboBox(&dialog);
            for (const auto& choice : choices) {
                recipe->addItem(QString::fromStdString(choice.getName()), choice.getId());
            }
            auto* servings = new QSpinBox(&dialog);
            servings->setRange(1, std::numeric_limits<int>::max());
            const int selected = existing ? recipe->findData(existing->recipeId) : 0;
            recipe->setCurrentIndex(selected >= 0 ? selected : 0);
            servings->setValue(existing ? existing->servings : choices.front().getServings());
            connect(recipe, &QComboBox::currentIndexChanged, &dialog, [servings, &choices](int index) {
                if (index >= 0) {
                    servings->setValue(choices[index].getServings());
                }
            });
            auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
            buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("Сохранить"));
            buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
            connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            auto* form = new QFormLayout(&dialog);
            form->addRow(QStringLiteral("Рецепт"), recipe);
            form->addRow(QStringLiteral("Порции"), servings);
            form->addRow(buttons);

            if (dialog.exec() == QDialog::Accepted) {
                try {
                    auto updated = data.plan;
                    app::MealPlannerService service(data.catalog, updated);
                    if (service.setMeal({date, meal, recipe->currentData().toInt(), servings->value()})) {
                        savePlan(std::move(updated));
                    }
                } catch (const std::exception& error) {
                    showError(this, error);
                }
            }
        }

        void MainWindow::clearMeal() {
            const int row = meals->currentRow();
            const int column = meals->currentColumn();
            if (row < 0 || column < 0) {
                return;
            }
            try {
                auto updated = data.plan;
                if (updated.removeEntry(isoDate(weekStart.addDays(row)), mealTypes[column])) {
                    savePlan(std::move(updated));
                }
            } catch (const std::exception& error) {
                showError(this, error);
            }
        }

        void MainWindow::savePlan(domain::MealPlan plan) {
            // publish the edit after saving the week
            repository.saveWeek(plan, isoDate(weekStart));
            data.plan = std::move(plan);
            refreshPlan();
            refreshShopping();
            statusBar()->showMessage(QStringLiteral("План сохранён"), 2500);
        }
    }
}
