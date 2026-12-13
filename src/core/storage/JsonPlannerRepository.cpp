#include "JsonPlannerRepository.hpp"
#include "../domain/Date.hpp"

#include <json-c/json.h>

#include <atomic>
#include <chrono>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace planner {
    namespace storage {
        namespace {
            namespace fs = std::filesystem;
            using Json = std::unique_ptr<json_object, decltype(&json_object_put)>;

            Json ownJson(json_object* value) {
                if (!value) {
                    throw std::bad_alloc();
                }
                return Json(value, json_object_put);
            }

            json_object* makeString(std::string_view value) {
                if (value.size() > std::numeric_limits<int>::max()) {
                    throw std::length_error("JSON string is too long");
                }
                return json_object_new_string_len(value.data(), static_cast<int>(value.size()));
            }

            void addField(json_object* object, const char* key, json_object* value) {
                auto owned = ownJson(value);
                if (json_object_object_add(object, key, owned.get()) != 0) {
                    throw std::bad_alloc();
                }
                owned.release();
            }

            void addItem(json_object* array, Json value) {
                if (json_object_array_add(array, value.get()) != 0) {
                    throw std::bad_alloc();
                }
                value.release();
            }

            json_object* getField(json_object* object, const char* key, json_type type) {
                json_object* value = nullptr;
                if (!json_object_is_type(object, json_type_object) ||
                    !json_object_object_get_ex(object, key, &value) || !json_object_is_type(value, type)) {
                    throw std::runtime_error(std::string("Invalid or missing JSON field: ") + key);
                }
                return value;
            }

            std::string readString(json_object* object, const char* key) {
                auto* value = getField(object, key, json_type_string);
                return std::string(json_object_get_string(value), json_object_get_string_len(value));
            }

            int readInt(json_object* object, const char* key) {
                const auto value = json_object_get_int64(getField(object, key, json_type_int));
                if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) {
                    throw std::runtime_error(std::string("Integer out of range: ") + key);
                }
                return static_cast<int>(value);
            }

            double readAmount(json_object* object) {
                json_object* value = nullptr;
                if (!json_object_is_type(object, json_type_object) ||
                    !json_object_object_get_ex(object, "amount", &value) ||
                    (!json_object_is_type(value, json_type_double) && !json_object_is_type(value, json_type_int))) {
                    throw std::runtime_error("Invalid or missing JSON field: amount");
                }
                return json_object_get_double(value);
            }

            constexpr std::string_view units[] = {"g", "ml", "pcs"};
            constexpr std::string_view meals[] = {"breakfast", "lunch", "dinner"};

            template <typename Enum, std::size_t size>
            std::string_view enumToString(Enum value, const std::string_view (&names)[size]) {
                const auto index = static_cast<std::size_t>(value);
                if (index >= size) {
                    throw std::invalid_argument("Unknown unit or meal type");
                }
                return names[index];
            }

            template <typename Enum, std::size_t size>
            Enum stringToEnum(std::string_view value, const std::string_view (&names)[size]) {
                for (std::size_t index = 0; index < size; ++index) {
                    if (names[index] == value) {
                        return static_cast<Enum>(index);
                    }
                }
                throw std::runtime_error("Unknown unit or meal type: " + std::string(value));
            }

            std::string recipeFileName(int id) {
                std::string digits = std::to_string(id);
                if (digits.size() < 3) {
                    digits.insert(0, 3 - digits.size(), '0');
                }
                return "recipe-" + digits + ".json";
            }

            std::vector<fs::path> jsonFiles(const fs::path& directory) {
                std::vector<fs::path> paths;
                if (fs::exists(directory)) {
                    for (const auto& entry : fs::directory_iterator(directory)) {
                        if (entry.is_regular_file() && entry.path().extension() == ".json") {
                            paths.push_back(entry.path());
                        }
                    }
                }
                return paths;
            }

            Json parseJson(std::string_view text) {
                if (text.size() > std::numeric_limits<int>::max()) {
                    throw std::length_error("JSON file is too large");
                }
                std::unique_ptr<json_tokener, decltype(&json_tokener_free)> parser(
                    json_tokener_new(), json_tokener_free);
                if (!parser) {
                    throw std::bad_alloc();
                }
                json_tokener_set_flags(parser.get(), JSON_TOKENER_STRICT | JSON_TOKENER_VALIDATE_UTF8);
                Json root(json_tokener_parse_ex(parser.get(), text.data(), static_cast<int>(text.size())),
                          json_object_put);
                if (!json_object_is_type(root.get(), json_type_object) ||
                    json_tokener_get_error(parser.get()) != json_tokener_success ||
                    json_tokener_get_parse_end(parser.get()) != text.size()) {
                    throw std::runtime_error("Expected a complete JSON object");
                }
                return root;
            }

            Json readJson(const fs::path& path) {
                std::ifstream file(path, std::ios::binary);
                file.exceptions(std::ios::failbit | std::ios::badbit);
                const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                return parseJson(text);
            }

            fs::path createTemporaryDirectory(const fs::path& parent) {
                static std::atomic<unsigned long long> sequence(0);
                const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
                while (true) {
                    auto path = parent / (".write-" + std::to_string(timestamp) + "-" +
                                          std::to_string(sequence.fetch_add(1)));
                    if (fs::create_directory(path)) {
                        return path;
                    }
                }
            }

            void writeJson(const fs::path& path, const Json& root) {
                const char* text = json_object_to_json_string_ext(root.get(), JSON_C_TO_STRING_PRETTY);
                if (!text) {
                    throw std::bad_alloc();
                }
                parseJson(text);
                fs::create_directories(path.parent_path());
                const auto temporary = createTemporaryDirectory(path.parent_path());

                // replace the file only after the write succeeds
                try {
                    const auto draft = temporary / path.filename();
                    std::ofstream file(draft, std::ios::binary | std::ios::trunc);
                    file.exceptions(std::ios::failbit | std::ios::badbit);
                    file << text << '\n';
                    file.close();
                    fs::rename(draft, path);
                } catch (...) {
                    std::error_code error;
                    fs::remove_all(temporary, error);
                    throw;
                }
                std::error_code error;
                fs::remove(temporary, error);
            }

            Json encodeRecipe(const domain::Recipe& recipe) {
                auto root = ownJson(json_object_new_object());
                addField(root.get(), "id", json_object_new_int(recipe.getId()));
                addField(root.get(), "name", makeString(recipe.getName()));
                addField(root.get(), "servings", json_object_new_int(recipe.getServings()));
                addField(root.get(), "cookingTimeMinutes", json_object_new_int(recipe.getCookingTimeMinutes()));

                auto ingredients = ownJson(json_object_new_array());
                for (const auto& ingredient : recipe.getIngredients()) {
                    auto item = ownJson(json_object_new_object());
                    addField(item.get(), "name", makeString(ingredient.name));
                    addField(item.get(), "amount", json_object_new_double(ingredient.amount));
                    addField(item.get(), "unit", makeString(enumToString(ingredient.measure, units)));
                    addItem(ingredients.get(), std::move(item));
                }
                addField(root.get(), "ingredients", ingredients.release());
                addField(root.get(), "instructions", makeString(recipe.getInstructions()));
                return root;
            }

            domain::Recipe decodeRecipe(json_object* root) {
                std::vector<domain::Ingredient> ingredients;
                auto* array = getField(root, "ingredients", json_type_array);
                const auto count = json_object_array_length(array);
                ingredients.reserve(count);
                for (std::size_t index = 0; index < count; ++index) {
                    auto* item = json_object_array_get_idx(array, index);
                    ingredients.push_back({readString(item, "name"), readAmount(item),
                                           stringToEnum<domain::Measure>(readString(item, "unit"), units)});
                }

                return domain::Recipe{readInt(root, "id"), readString(root, "name"),
                                      readInt(root, "servings"), readInt(root, "cookingTimeMinutes"),
                                      std::move(ingredients), readString(root, "instructions")};
            }

            Json encodeEntry(const domain::MealEntry& entry) {
                auto item = ownJson(json_object_new_object());
                addField(item.get(), "date", makeString(entry.date));
                addField(item.get(), "meal", makeString(enumToString(entry.meal, meals)));
                addField(item.get(), "recipeId", json_object_new_int(entry.recipeId));
                addField(item.get(), "servings", json_object_new_int(entry.servings));
                return item;
            }

            domain::MealEntry decodeEntry(json_object* item) {
                return {readString(item, "date"), stringToEnum<domain::MealType>(readString(item, "meal"), meals),
                        readInt(item, "recipeId"), readInt(item, "servings")};
            }
        }

        JsonPlannerRepository::JsonPlannerRepository(std::filesystem::path dataDirectory)
            : dataDirectory(std::move(dataDirectory)) {
        }

        PlannerData JsonPlannerRepository::load() const {
            PlannerData data;
            for (const auto& path : jsonFiles(dataDirectory / "recipes")) {
                try {
                    const auto root = readJson(path);
                    auto recipe = decodeRecipe(root.get());
                    if (path.filename() != recipeFileName(recipe.getId())) {
                        throw std::runtime_error("Recipe ID does not match the filename");
                    }
                    data.catalog.addRecipe(std::move(recipe));
                } catch (const std::exception& error) {
                    throw std::runtime_error(path.string() + ": " + error.what());
                }
            }

            // load all weeks into the same plan
            for (const auto& path : jsonFiles(dataDirectory / "plans")) {
                try {
                    const auto root = readJson(path);
                    const auto weekStart = readString(root.get(), "weekStart");
                    const auto weekEnd = domain::getWeekEnd(weekStart);
                    if (path.filename() != weekStart + ".json") {
                        throw std::runtime_error("Week start does not match the filename");
                    }

                    auto* entries = getField(root.get(), "entries", json_type_array);
                    const auto count = json_object_array_length(entries);
                    for (std::size_t index = 0; index < count; ++index) {
                        auto entry = decodeEntry(json_object_array_get_idx(entries, index));
                        if (entry.date < weekStart || entry.date > weekEnd) {
                            throw std::runtime_error("Meal date is outside its week");
                        }
                        if (!data.catalog.containsRecipe(entry.recipeId)) {
                            throw std::runtime_error("Unknown recipe ID: " + std::to_string(entry.recipeId));
                        }
                        if (data.plan.getEntry(entry.date, entry.meal)) {
                            throw std::runtime_error("Duplicate meal entry");
                        }
                        data.plan.setEntry(std::move(entry));
                    }
                } catch (const std::exception& error) {
                    throw std::runtime_error(path.string() + ": " + error.what());
                }
            }
            return data;
        }

        void JsonPlannerRepository::saveRecipe(const domain::Recipe& recipe) const {
            const auto path = dataDirectory / "recipes" / recipeFileName(recipe.getId());
            writeJson(path, encodeRecipe(recipe));
        }

        bool JsonPlannerRepository::removeRecipe(int id) const {
            if (id <= 0) {
                return false;
            }
            const auto path = dataDirectory / "recipes" / recipeFileName(id);
            if (!fs::is_regular_file(path)) {
                return false;
            }
            if (load().plan.usesRecipe(id)) {
                throw std::logic_error("Recipe is used in a saved meal plan");
            }
            return fs::remove(path);
        }

        void JsonPlannerRepository::saveWeek(const domain::MealPlan& plan, const std::string& weekStart) const {
            const auto weekEnd = domain::getWeekEnd(weekStart);
            const auto path = dataDirectory / "plans" / (weekStart + ".json");
            auto root = ownJson(json_object_new_object());
            auto entries = ownJson(json_object_new_array());
            for (const auto& entry : plan.getEntries(weekStart, weekEnd)) {
                if (!fs::is_regular_file(dataDirectory / "recipes" / recipeFileName(entry.recipeId))) {
                    throw std::logic_error("Save recipe before saving the week: " + std::to_string(entry.recipeId));
                }
                addItem(entries.get(), encodeEntry(entry));
            }
            addField(root.get(), "weekStart", makeString(weekStart));
            addField(root.get(), "entries", entries.release());
            writeJson(path, root);
        }
    }
}
