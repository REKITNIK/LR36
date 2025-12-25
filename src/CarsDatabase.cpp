// src/CarsDatabase.cpp
#include "CarsDatabase.h"
#include <pqxx/pqxx>
#include <stdexcept>
#include <sstream>
#include <iomanip>

CarsDatabase::CarsDatabase(const std::string& conn_str) {
    try {
        conn = new pqxx::connection(conn_str);
        if (!conn->is_open()) {
            delete conn;
            throw std::runtime_error("Failed to connect to database");
        }
        std::cout << "Connected to PostgreSQL database: " << conn->dbname() << std::endl;
    } catch (const std::exception& e) {
        throw std::runtime_error("Database connection error: " + std::string(e.what()));
    }
}

CarsDatabase::~CarsDatabase() {
    if (conn) {
        conn->close();
        delete conn;
    }
}

bool CarsDatabase::isConnected() const {
    return conn && conn->is_open();
}

// === ОПЕРАЦИИ С ПЕРСОНАЖАМИ ===

void CarsDatabase::addCharacter(const std::string& name, const std::string& model, 
                               const std::string& manufacturer, int year, 
                               bool is_professional, int horsepower, 
                               int voice_actor_id, int popularity_rating) {
    pqxx::work txn(*conn);
    try {
        // Если voice_actor_id == 0, устанавливаем его как NULL
        if (voice_actor_id == 0) {
            txn.exec_params(
                "INSERT INTO characters (name, model, manufacturer, year, "
                "is_professional, horsepower, voice_actor_id, popularity_rating) "
                "VALUES ($1, $2, $3, $4, $5, $6, NULL, $7)",
                name, model, manufacturer, year, is_professional, 
                horsepower, popularity_rating
            );
        } else {
            // Проверяем существование актёра
            auto check = txn.exec_params("SELECT COUNT(*) FROM voice_actors WHERE id = $1", voice_actor_id);
            if (check[0][0].as<int>() == 0) {
                throw std::runtime_error("Voice actor with ID " + std::to_string(voice_actor_id) + " does not exist");
            }
            
            txn.exec_params(
                "INSERT INTO characters (name, model, manufacturer, year, "
                "is_professional, horsepower, voice_actor_id, popularity_rating) "
                "VALUES ($1, $2, $3, $4, $5, $6, $7, $8)",
                name, model, manufacturer, year, is_professional, 
                horsepower, voice_actor_id, popularity_rating
            );
        }
        txn.commit();
        std::cout << "✓ Character added: " << name << std::endl;
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to add character: " + std::string(e.what()));
    }
}

void CarsDatabase::updateCharacterModel(int character_id, const std::string& new_model) {
    pqxx::work txn(*conn);
    try {
        // Проверяем существование персонажа
        auto check = txn.exec_params("SELECT COUNT(*) FROM characters WHERE id = $1", character_id);
        if (check[0][0].as<int>() == 0) {
            throw std::runtime_error("Character with ID " + std::to_string(character_id) + " does not exist");
        }
        
        txn.exec_params(
            "UPDATE characters SET model = $1 WHERE id = $2",
            new_model, character_id
        );
        txn.commit();
        std::cout << "✓ Character ID " << character_id << " model updated to: " << new_model << std::endl;
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to update character: " + std::string(e.what()));
    }
}

void CarsDatabase::updateCharacterPopularity(int character_id, int new_rating) {
    if (new_rating < 0 || new_rating > 100) {
        throw std::runtime_error("Popularity rating must be between 0 and 100");
    }
    
    pqxx::work txn(*conn);
    try {
        txn.exec_params(
            "UPDATE characters SET popularity_rating = $1 WHERE id = $2",
            new_rating, character_id
        );
        txn.commit();
        std::cout << "✓ Character ID " << character_id << " popularity updated to: " << new_rating << "/100" << std::endl;
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to update popularity: " + std::string(e.what()));
    }
}

void CarsDatabase::deleteCharacter(int character_id) {
    pqxx::work txn(*conn);
    try {
        // Проверяем существование персонажа
        auto check = txn.exec_params("SELECT name FROM characters WHERE id = $1", character_id);
        if (check.empty()) {
            throw std::runtime_error("Character with ID " + std::to_string(character_id) + " does not exist");
        }
        
        std::string name = check[0][0].as<std::string>();
        
        // Автоматически удалятся связанные записи благодаря CASCADE
        txn.exec_params("DELETE FROM characters WHERE id = $1", character_id);
        txn.commit();
        std::cout << "✓ Character '" << name << "' (ID: " << character_id << ") and all related data deleted" << std::endl;
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to delete character: " + std::string(e.what()));
    }
}

// === ОПЕРАЦИИ С ИГРУШКАМИ ===

void CarsDatabase::addToy(int character_id, const std::string& product_code, 
                         const std::string& toy_name, const std::string& scale,
                         int release_year, double retail_price, 
                         double market_price, bool is_limited_edition, 
                         int stock_quantity) {
    if (release_year < 2006) {
        throw std::runtime_error("Release year must be 2006 or later (first Cars movie)");
    }
    
    pqxx::work txn(*conn);
    try {
        // Проверяем существование персонажа
        auto check_char = txn.exec_params("SELECT COUNT(*) FROM characters WHERE id = $1", character_id);
        if (check_char[0][0].as<int>() == 0) {
            throw std::runtime_error("Character with ID " + std::to_string(character_id) + " does not exist");
        }
        
        // Проверяем уникальность product_code
        auto check_code = txn.exec_params("SELECT COUNT(*) FROM mattel_toys WHERE product_code = $1", product_code);
        if (check_code[0][0].as<int>() > 0) {
            throw std::runtime_error("Product code '" + product_code + "' already exists");
        }
        
        txn.exec_params(
            "INSERT INTO mattel_toys (character_id, product_code, toy_name, scale, "
            "release_year, retail_price, current_market_price, "
            "is_limited_edition, stock_quantity) "
            "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9)",
            character_id, product_code, toy_name, scale, release_year,
            retail_price, market_price, is_limited_edition, stock_quantity
        );
        txn.commit();
        std::cout << "✓ Toy added: " << toy_name << " (Product Code: " << product_code << ")" << std::endl;
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to add toy: " + std::string(e.what()));
    }
}

void CarsDatabase::updateToyPrice(int toy_id, double new_price, const std::string& reason) {
    if (new_price <= 0) {
        throw std::runtime_error("Price must be positive");
    }
    
    pqxx::work txn(*conn);
    try {
        // Используем функцию из базы данных
        txn.exec_params(
            "SELECT update_toy_price($1, $2, $3)",
            toy_id, new_price, reason.empty() ? "Manual update" : reason
        );
        txn.commit();
        std::cout << "✓ Toy price updated to: $" << std::fixed << std::setprecision(2) << new_price << std::endl;
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to update toy price: " + std::string(e.what()));
    }
}

void CarsDatabase::addToyReview(int toy_id, const std::string& username, 
                               int rating, const std::string& review_text, 
                               bool is_verified) {
    if (rating < 1 || rating > 5) {
        throw std::runtime_error("Rating must be between 1 and 5");
    }
    
    pqxx::work txn(*conn);
    try {
        // Проверяем существование игрушки
        auto check = txn.exec_params("SELECT COUNT(*) FROM mattel_toys WHERE id = $1", toy_id);
        if (check[0][0].as<int>() == 0) {
            throw std::runtime_error("Toy with ID " + std::to_string(toy_id) + " does not exist");
        }
        
        txn.exec_params(
            "INSERT INTO toy_reviews (toy_id, username, rating, review_text, is_verified_purchase) "
            "VALUES ($1, $2, $3, $4, $5)",
            toy_id, username, rating, review_text, is_verified
        );
        txn.commit();
        std::cout << "✓ Review added for toy ID " << toy_id << " by " << username << std::endl;
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to add review: " + std::string(e.what()));
    }
}

// === ОПЕРАЦИИ С АКТЁРАМИ ===

void CarsDatabase::addVoiceActor(const std::string& name, const std::string& country, 
                                int birth_year, bool is_user_submitted,
                                const std::string& submitted_by) {
    if (birth_year < 1900) {
        throw std::runtime_error("Birth year must be 1900 or later");
    }
    
    pqxx::work txn(*conn);
    try {
        if (is_user_submitted) {
            // Используем функцию из базы данных
            auto result = txn.exec_params(
                "SELECT add_user_voice_actor($1, $2, $3, $4) as new_id",
                name, country, birth_year, submitted_by.empty() ? "anonymous" : submitted_by
            );
            txn.commit();
            int new_id = result[0]["new_id"].as<int>();
            std::cout << "✓ User-submitted voice actor added (ID: " << new_id << ", pending approval)" << std::endl;
        } else {
            txn.exec_params(
                "INSERT INTO voice_actors (name, country, birth_year) "
                "VALUES ($1, $2, $3) RETURNING id",
                name, country, birth_year
            );
            txn.commit();
            std::cout << "✓ Voice actor added: " << name << std::endl;
        }
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to add voice actor: " + std::string(e.what()));
    }
}

void CarsDatabase::approveVoiceActor(int actor_id) {
    pqxx::work txn(*conn);
    try {
        // Проверяем существование актёра
        auto check = txn.exec_params("SELECT name, is_user_submitted FROM voice_actors WHERE id = $1", actor_id);
        if (check.empty()) {
            throw std::runtime_error("Voice actor with ID " + std::to_string(actor_id) + " does not exist");
        }
        
        if (!check[0]["is_user_submitted"].as<bool>()) {
            throw std::runtime_error("Voice actor with ID " + std::to_string(actor_id) + " was not user-submitted");
        }
        
        txn.exec_params(
            "UPDATE voice_actors SET is_approved = TRUE WHERE id = $1",
            actor_id
        );
        txn.commit();
        std::cout << "✓ Voice actor '" << check[0]["name"].as<std::string>() 
                  << "' (ID: " << actor_id << ") approved" << std::endl;
    } catch (const std::exception& e) {
        txn.abort();
        throw std::runtime_error("Failed to approve voice actor: " + std::string(e.what()));
    }
}

// === ОТЧЁТЫ И АНАЛИТИКА ===

void CarsDatabase::getAllCharactersWithActors() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT c.id, c.name, c.model, c.manufacturer, c.year, c.horsepower, "
            "c.popularity_rating, "
            "CASE WHEN c.is_professional THEN 'Professional' ELSE 'Amateur' END as type, "
            "v.name as actor_name "
            "FROM characters c "
            "LEFT JOIN voice_actors v ON c.voice_actor_id = v.id "
            "ORDER BY c.popularity_rating DESC, c.name"
        );

        std::cout << "\n" << std::string(100, '=') << std::endl;
        std::cout << "ALL CHARACTERS WITH VOICE ACTORS AND DETAILS" << std::endl;
        std::cout << std::string(100, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No characters found in the database." << std::endl;
            return;
        }
        
        std::cout << std::left 
                  << std::setw(5) << "ID"
                  << std::setw(20) << "Name"
                  << std::setw(15) << "Model"
                  << std::setw(15) << "Manufacturer"
                  << std::setw(8) << "Year"
                  << std::setw(8) << "HP"
                  << std::setw(12) << "Popularity"
                  << std::setw(12) << "Type"
                  << std::setw(20) << "Voice Actor" 
                  << std::endl;
        std::cout << std::string(115, '-') << std::endl;

        for (const auto& row : res) {
            std::string popularity = row["popularity_rating"].is_null() ? 
                "0" : row["popularity_rating"].as<std::string>();
            
            std::cout << std::left 
                      << std::setw(5) << row["id"].as<int>()
                      << std::setw(20) << row["name"].as<std::string>()
                      << std::setw(15) << row["model"].as<std::string>()
                      << std::setw(15) << row["manufacturer"].as<std::string>()
                      << std::setw(8) << row["year"].as<int>()
                      << std::setw(8) << row["horsepower"].as<int>()
                      << std::setw(12) << (popularity + "/100")
                      << std::setw(12) << row["type"].as<std::string>()
                      << std::setw(20) << (row["actor_name"].is_null() ? 
                                          "None" : row["actor_name"].as<std::string>())
                      << std::endl;
        }
        
        std::cout << "\nTotal characters: " << res.size() << std::endl;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get characters: " + std::string(e.what()));
    }
}

void CarsDatabase::getToyCatalog() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT character_name, toy_name, product_code, scale, "
            "retail_price, current_market_price, stock_quantity, "
            "price_change_percent, price_status "
            "FROM toy_catalog "
            "ORDER BY character_name"
        );

        std::cout << "\n" << std::string(120, '=') << std::endl;
        std::cout << "MATTEL TOYS CATALOG" << std::endl;
        std::cout << std::string(120, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No toys found in the catalog." << std::endl;
            return;
        }
        
        std::cout << std::left 
                  << std::setw(20) << "Character"
                  << std::setw(25) << "Toy Name"
                  << std::setw(15) << "Product Code"
                  << std::setw(10) << "Scale"
                  << std::setw(12) << "Retail Price"
                  << std::setw(15) << "Market Price"
                  << std::setw(10) << "Stock"
                  << std::setw(15) << "Price Change"
                  << std::setw(15) << "Status" 
                  << std::endl;
        std::cout << std::string(137, '-') << std::endl;

        for (const auto& row : res) {
            std::string price_change = row["price_change_percent"].is_null() ? 
                "0.00" : row["price_change_percent"].as<std::string>();
            std::string change_display = price_change + "%";
            
            // Цветовая индикация
            double change = std::stod(price_change);
            if (change > 0) change_display = "📈 +" + change_display;
            else if (change < 0) change_display = "📉 " + change_display;
            else change_display = "➖ " + change_display;
            
            std::string stock_status;
            int stock = row["stock_quantity"].as<int>();
            if (stock == 0) stock_status = "❌ Out";
            else if (stock < 10) stock_status = "⚠️ Low (" + std::to_string(stock) + ")";
            else stock_status = "✅ " + std::to_string(stock);
            
            std::cout << std::left 
                      << std::setw(20) << row["character_name"].as<std::string>()
                      << std::setw(25) << row["toy_name"].as<std::string>()
                      << std::setw(15) << row["product_code"].as<std::string>()
                      << std::setw(10) << row["scale"].as<std::string>()
                      << std::setw(12) << ("$" + row["retail_price"].as<std::string>())
                      << std::setw(15) << ("$" + row["current_market_price"].as<std::string>())
                      << std::setw(10) << stock_status
                      << std::setw(15) << change_display
                      << std::setw(15) << row["price_status"].as<std::string>()
                      << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get toy catalog: " + std::string(e.what()));
    }
}

// ... остальные методы (они аналогичны, но используют *conn вместо conn) ...

void CarsDatabase::getUserSubmittedActors(bool pending_only) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        std::string query;
        
        if (pending_only) {
            query = "SELECT * FROM voice_actors WHERE is_user_submitted = TRUE AND is_approved = FALSE ORDER BY submission_date";
        } else {
            query = "SELECT * FROM user_submitted_voice_actors ORDER BY submission_date";
        }
        
        pqxx::result res = txn.exec(query);

        std::string title = pending_only ? "PENDING USER-SUBMITTED VOICE ACTORS" : "USER-SUBMITTED VOICE ACTORS";
        
        std::cout << "\n" << std::string(80, '=') << std::endl;
        std::cout << title << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No " << (pending_only ? "pending " : "") << "user-submitted voice actors found." << std::endl;
            return;
        }
        
        for (const auto& row : res) {
            std::string status = pending_only ? "⏳ Pending" : "✅ Approved";
            std::cout << "• " << row["name"].as<std::string>()
                      << " (" << row["country"].as<std::string>() << ", " 
                      << row["birth_year"].as<int>() << ")"
                      << std::endl;
            
            if (row["submitted_by"].is_null()) {
                std::cout << "  Submitted by: Unknown";
            } else {
                std::cout << "  Submitted by: " << row["submitted_by"].as<std::string>();
            }
            
            if (row["submission_date"].is_null()) {
                std::cout << " | Date: Unknown";
            } else {
                std::string date_str = row["submission_date"].as<std::string>();
                std::cout << " | Date: " << date_str.substr(0, 10);
            }
            
            std::cout << " | Status: " << status
                      << std::endl << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get user-submitted actors: " + std::string(e.what()));
    }
}

// Добавьте остальные методы аналогичным образом...

void CarsDatabase::printTable(const std::string& table_name) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        // Проверяем существование таблицы
        std::string safe_table = txn.quote_name(table_name);
        pqxx::result res = txn.exec("SELECT * FROM " + safe_table + " LIMIT 50");
        
        std::cout << "\n" << std::string(60, '=') << std::endl;
        std::cout << "TABLE: " << table_name << " (first 50 rows)" << std::endl;
        std::cout << std::string(60, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "Table is empty or does not exist" << std::endl;
            return;
        }
        
        // Выводим заголовки
        for (pqxx::row_size_type i = 0; i < res.columns(); ++i) {
            std::cout << std::setw(20) << std::left << res.column_name(i);
        }
        std::cout << std::endl << std::string(20 * res.columns(), '-') << std::endl;
        
        // Выводим данные
        for (const auto& row : res) {
            for (pqxx::row_size_type i = 0; i < row.size(); ++i) {
                if (row[i].is_null()) {
                    std::cout << std::setw(20) << std::left << "[NULL]";
                } else {
                    std::cout << std::setw(20) << std::left << row[i].c_str();
                }
            }
            std::cout << std::endl;
        }
        
        std::cout << "\nTotal rows: " << res.size() << " (showing first 50)" << std::endl;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to print table: " + std::string(e.what()));
    }
}

// === РЕАЛИЗАЦИИ ОСТАВШИХСЯ МЕТОДОВ ===

void CarsDatabase::findCharactersByYear(int min_year) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec_params(
            "SELECT name, model, year, manufacturer, horsepower, popularity_rating "
            "FROM characters "
            "WHERE year >= $1 "
            "ORDER BY year DESC",
            min_year
        );

        std::cout << "\n" << std::string(70, '=') << std::endl;
        std::cout << "CHARACTERS FROM YEAR " << min_year << " AND NEWER" << std::endl;
        std::cout << std::string(70, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No characters found from year " << min_year << " or newer." << std::endl;
            return;
        }
        
        for (const auto& row : res) {
            std::cout << "• " << row["name"].as<std::string>()
                      << " | Model: " << row["model"].as<std::string>()
                      << " (" << row["manufacturer"].as<std::string>() << ")"
                      << " | Year: " << row["year"].as<int>()
                      << " | HP: " << row["horsepower"].as<int>()
                      << " | Popularity: " << row["popularity_rating"].as<int>() << "/100"
                      << std::endl;
        }
        
        std::cout << "\nTotal: " << res.size() << " characters" << std::endl;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to find characters by year: " + std::string(e.what()));
    }
}

void CarsDatabase::countCharactersByProfessionalism() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT is_professional, COUNT(*) as count, "
            "ROUND(AVG(popularity_rating), 1) as avg_popularity, "
            "ROUND(AVG(horsepower), 0) as avg_horsepower "
            "FROM characters "
            "GROUP BY is_professional"
        );

        std::cout << "\n" << std::string(60, '=') << std::endl;
        std::cout << "CHARACTER COUNT BY PROFESSIONALISM" << std::endl;
        std::cout << std::string(60, '=') << std::endl;
        
        for (const auto& row : res) {
            std::string type = row["is_professional"].as<bool>() ? "🏁 Professional Racers" : "🚗 Amateur Cars";
            std::cout << type << ": " << row["count"].as<int>() << " characters" << std::endl;
            std::cout << "   Average Popularity: " << row["avg_popularity"].as<std::string>() << "/100" << std::endl;
            std::cout << "   Average Horsepower: " << row["avg_horsepower"].as<std::string>() << " HP" << std::endl << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to count characters by professionalism: " + std::string(e.what()));
    }
}

void CarsDatabase::getActorsWithCharacterCount() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT v.name, v.country, v.birth_year, "
            "COUNT(c.id) as character_count, "
            "STRING_AGG(c.name, ', ' ORDER BY c.popularity_rating DESC) as characters "
            "FROM voice_actors v "
            "LEFT JOIN characters c ON v.id = c.voice_actor_id "
            "GROUP BY v.id, v.name, v.country, v.birth_year "
            "HAVING COUNT(c.id) > 0 "
            "ORDER BY character_count DESC, v.name"
        );

        std::cout << "\n" << std::string(70, '=') << std::endl;
        std::cout << "ACTORS WITH VOICED CHARACTERS" << std::endl;
        std::cout << std::string(70, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No actors found with voiced characters." << std::endl;
            return;
        }
        
        for (const auto& row : res) {
            int age = 2024 - row["birth_year"].as<int>(); // Примерный расчет возраста
            std::cout << "🎤 " << row["name"].as<std::string>()
                      << " (" << row["country"].as<std::string>() << ", " 
                      << age << " years old)"
                      << std::endl;
            std::cout << "   Characters voiced: " << row["character_count"].as<int>() << std::endl;
            std::cout << "   Characters: " << row["characters"].as<std::string>() << std::endl << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get actors with character count: " + std::string(e.what()));
    }
}

void CarsDatabase::getMoviesWithCharacters() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT m.title, m.release_year, m.director, m.box_office, "
            "COUNT(DISTINCT c.id) as character_count, "
            "STRING_AGG(DISTINCT c.name, ', ' ORDER BY c.name) as characters "
            "FROM movies m "
            "JOIN character_movie_race cmr ON m.id = cmr.movie_id "
            "JOIN characters c ON cmr.character_id = c.id "
            "GROUP BY m.id, m.title, m.release_year, m.director, m.box_office "
            "ORDER BY m.release_year"
        );

        std::cout << "\n" << std::string(80, '=') << std::endl;
        std::cout << "MOVIES WITH CHARACTERS" << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No movies found in the database." << std::endl;
            return;
        }
        
        for (const auto& row : res) {
            std::cout << "🎬 " << row["title"].as<std::string>() 
                      << " (" << row["release_year"].as<int>() << ")" << std::endl;
            std::cout << "   Director: " << row["director"].as<std::string>() << std::endl;
            
            if (!row["box_office"].is_null()) {
                double box_office = row["box_office"].as<double>();
                std::cout << "   Box Office: $" << std::fixed << std::setprecision(0) 
                          << box_office << std::endl;
            }
            
            std::cout << "   Characters (" << row["character_count"].as<int>() << "): " 
                      << row["characters"].as<std::string>() << std::endl << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get movies with characters: " + std::string(e.what()));
    }
}

void CarsDatabase::findDuplicateModels() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT model, manufacturer, COUNT(*) as count, "
            "STRING_AGG(name, ', ' ORDER BY name) as characters "
            "FROM characters "
            "GROUP BY model, manufacturer "
            "HAVING COUNT(*) > 1 "
            "ORDER BY count DESC"
        );

        std::cout << "\n" << std::string(70, '=') << std::endl;
        std::cout << "DUPLICATE CAR MODELS" << std::endl;
        std::cout << std::string(70, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "✅ No duplicate models found" << std::endl;
        } else {
            for (const auto& row : res) {
                std::cout << "⚠️  Model: " << row["model"].as<std::string>()
                          << " (" << row["manufacturer"].as<std::string>() << ")"
                          << " | Count: " << row["count"].as<int>() << std::endl;
                std::cout << "   Characters: " << row["characters"].as<std::string>() << std::endl << std::endl;
            }
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to find duplicate models: " + std::string(e.what()));
    }
}

void CarsDatabase::getRaceResults() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT r.name as race_name, r.location, r.track_length_km, "
            "c.name as character_name, cmr.position, m.title as movie_title, "
            "r.prize_money, c.model, c.manufacturer "
            "FROM character_movie_race cmr "
            "JOIN races r ON cmr.race_id = r.id "
            "JOIN characters c ON cmr.character_id = c.id "
            "JOIN movies m ON cmr.movie_id = m.id "
            "WHERE cmr.position <= 3 "
            "ORDER BY r.name, cmr.position"
        );

        std::cout << "\n" << std::string(100, '=') << std::endl;
        std::cout << "RACE RESULTS (TOP 3)" << std::endl;
        std::cout << std::string(100, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No race results found." << std::endl;
            return;
        }
        
        std::string current_race;
        for (const auto& row : res) {
            std::string race_name = row["race_name"].as<std::string>();
            
            // Выводим заголовок для новой гонки
            if (race_name != current_race) {
                current_race = race_name;
                std::cout << "\n🏁 " << current_race 
                          << " (" << row["location"].as<std::string>() << ")"
                          << " | Track: " << row["track_length_km"].as<std::string>() << " km"
                          << std::endl;
                std::cout << std::string(80, '-') << std::endl;
            }
            
            std::string position_emoji;
            int pos = row["position"].as<int>();
            if (pos == 1) position_emoji = "🥇";
            else if (pos == 2) position_emoji = "🥈";
            else if (pos == 3) position_emoji = "🥉";
            
            std::cout << "   " << position_emoji << " " << std::setw(2) << pos << ". "
                      << row["character_name"].as<std::string>()
                      << " (" << row["model"].as<std::string>() << " "
                      << row["manufacturer"].as<std::string>() << ")" << std::endl;
            std::cout << "      Movie: " << row["movie_title"].as<std::string>()
                      << " | Prize: $" << row["prize_money"].as<std::string>() << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get race results: " + std::string(e.what()));
    }
}

void CarsDatabase::getLimitedEditionToys() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT tc.*, mt.release_year, mt.retail_price "
            "FROM toy_catalog tc "
            "JOIN mattel_toys mt ON tc.product_code = mt.product_code "
            "WHERE mt.is_limited_edition = TRUE "
            "ORDER BY mt.release_year DESC, tc.current_market_price DESC"
        );

        std::cout << "\n" << std::string(90, '=') << std::endl;
        std::cout << "LIMITED EDITION TOYS" << std::endl;
        std::cout << std::string(90, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No limited edition toys found." << std::endl;
            return;
        }
        
        for (const auto& row : res) {
            std::cout << "⭐ " << row["toy_name"].as<std::string>()
                      << " (" << row["character_name"].as<std::string>() << ")"
                      << std::endl;
            std::cout << "   Product Code: " << row["product_code"].as<std::string>()
                      << " | Scale: " << row["scale"].as<std::string>()
                      << " | Release: " << row["release_year"].as<int>()
                      << std::endl;
            std::cout << "   Retail: $" << row["retail_price"].as<std::string>()
                      << " | Market: $" << row["current_market_price"].as<std::string>()
                      << " (" << row["price_change_percent"].as<std::string>() << "%)"
                      << std::endl;
            std::cout << "   Stock: " << row["stock_quantity"].as<int>()
                      << " | Status: " << row["price_status"].as<std::string>()
                      << std::endl << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get limited edition toys: " + std::string(e.what()));
    }
}

void CarsDatabase::getTopRatedToys(int limit) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec_params(
            "SELECT mt.toy_name, c.name as character_name, "
            "ROUND(AVG(tr.rating), 2) as avg_rating, "
            "COUNT(tr.id) as review_count, "
            "mt.current_market_price, mt.stock_quantity, "
            "mt.is_limited_edition "
            "FROM mattel_toys mt "
            "JOIN characters c ON mt.character_id = c.id "
            "LEFT JOIN toy_reviews tr ON mt.id = tr.toy_id "
            "GROUP BY mt.id, c.name "
            "HAVING COUNT(tr.id) >= 1 "
            "ORDER BY avg_rating DESC "
            "LIMIT $1",
            limit
        );

        std::cout << "\n" << std::string(80, '=') << std::endl;
        std::cout << "TOP " << limit << " RATED TOYS (min. 1 review)" << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No toys with reviews found." << std::endl;
            return;
        }
        
        int rank = 1;
        for (const auto& row : res) {
            double rating = row["avg_rating"].as<double>();
            std::string stars;
            for (int i = 0; i < 5; i++) {
                stars += (i < static_cast<int>(rating)) ? "★" : "☆";
            }
            
            std::string limited = row["is_limited_edition"].as<bool>() ? " ⭐ LIMITED" : "";
            
            std::cout << rank++ << ". " << stars << " " << std::fixed << std::setprecision(1) << rating
                      << " - " << row["toy_name"].as<std::string>()
                      << " (" << row["character_name"].as<std::string>() << ")" << limited
                      << std::endl;
            std::cout << "    Reviews: " << row["review_count"].as<int>()
                      << " | Price: $" << row["current_market_price"].as<std::string>()
                      << " | Stock: " << row["stock_quantity"].as<int>()
                      << std::endl << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get top rated toys: " + std::string(e.what()));
    }
}

void CarsDatabase::getToysByPriceRange(double min_price, double max_price) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    if (min_price < 0 || max_price < 0 || min_price > max_price) {
        throw std::runtime_error("Invalid price range");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec_params(
            "SELECT tc.character_name, tc.toy_name, tc.current_market_price, "
            "tc.stock_quantity, tc.price_status, mt.is_limited_edition, "
            "mt.product_code, mt.scale "
            "FROM toy_catalog tc "
            "JOIN mattel_toys mt ON tc.product_code = mt.product_code "
            "WHERE tc.current_market_price BETWEEN $1 AND $2 "
            "ORDER BY tc.current_market_price",
            min_price, max_price
        );

        std::cout << "\n" << std::string(90, '=') << std::endl;
        std::cout << "TOYS IN PRICE RANGE: $" << std::fixed << std::setprecision(2) 
                  << min_price << " - $" << max_price << std::endl;
        std::cout << std::string(90, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No toys found in this price range." << std::endl;
            return;
        }
        
        for (const auto& row : res) {
            std::string limited = row["is_limited_edition"].as<bool>() ? "⭐ LIMITED" : "";
            std::string stock_status;
            int stock = row["stock_quantity"].as<int>();
            if (stock == 0) stock_status = "❌ Out of stock";
            else if (stock < 5) stock_status = "⚠️ Low stock (" + std::to_string(stock) + ")";
            else stock_status = "✅ In stock (" + std::to_string(stock) + ")";
            
            std::cout << "• " << row["toy_name"].as<std::string>()
                      << " (" << row["character_name"].as<std::string>() << ")"
                      << " " << limited << std::endl;
            std::cout << "   Price: $" << row["current_market_price"].as<std::string>()
                      << " | Code: " << row["product_code"].as<std::string>()
                      << " | Scale: " << row["scale"].as<std::string>() << std::endl;
            std::cout << "   Status: " << row["price_status"].as<std::string>()
                      << " | " << stock_status
                      << std::endl << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get toys by price range: " + std::string(e.what()));
    }
}

void CarsDatabase::getCharactersWithoutToys() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT c.id, c.name, c.model, c.manufacturer, c.popularity_rating, "
            "c.horsepower, c.year, v.name as voice_actor "
            "FROM characters c "
            "LEFT JOIN mattel_toys mt ON c.id = mt.character_id "
            "LEFT JOIN voice_actors v ON c.voice_actor_id = v.id "
            "WHERE mt.id IS NULL "
            "ORDER BY c.popularity_rating DESC, c.name"
        );

        std::cout << "\n" << std::string(80, '=') << std::endl;
        std::cout << "CHARACTERS WITHOUT MATTEL TOYS" << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "🎉 All characters have toys!" << std::endl;
        } else {
            std::cout << "Found " << res.size() << " characters without toys:" << std::endl << std::endl;
            
            for (const auto& row : res) {
                std::cout << "⚠️  " << row["name"].as<std::string>()
                          << " (ID: " << row["id"].as<int>() << ")" << std::endl;
                std::cout << "   Model: " << row["model"].as<std::string>()
                          << " " << row["manufacturer"].as<std::string>()
                          << " | Year: " << row["year"].as<int>()
                          << " | HP: " << row["horsepower"].as<int>() << std::endl;
                std::cout << "   Popularity: " << row["popularity_rating"].as<int>() << "/100"
                          << " | Voice Actor: " << (row["voice_actor"].is_null() ? 
                                                   "None" : row["voice_actor"].as<std::string>())
                          << std::endl << std::endl;
            }
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get characters without toys: " + std::string(e.what()));
    }
}

void CarsDatabase::getPriceHistory(int toy_id) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        // Сначала получаем информацию об игрушке
        auto toy_info = txn.exec_params(
            "SELECT mt.toy_name, c.name as character_name "
            "FROM mattel_toys mt "
            "JOIN characters c ON mt.character_id = c.id "
            "WHERE mt.id = $1",
            toy_id
        );
        
        if (toy_info.empty()) {
            throw std::runtime_error("Toy with ID " + std::to_string(toy_id) + " not found");
        }
        
        std::string toy_name = toy_info[0]["toy_name"].as<std::string>();
        std::string character_name = toy_info[0]["character_name"].as<std::string>();
        
        // Получаем историю цен
        pqxx::result res = txn.exec_params(
            "SELECT ph.price, ph.change_date, ph.reason "
            "FROM price_history ph "
            "WHERE ph.toy_id = $1 "
            "ORDER BY ph.change_date DESC",
            toy_id
        );

        std::cout << "\n" << std::string(80, '=') << std::endl;
        std::cout << "PRICE HISTORY: " << toy_name 
                  << " (" << character_name << ")" << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No price history found for this toy." << std::endl;
            return;
        }
        
        double first_price = 0, last_price = 0;
        std::string first_date, last_date;
        
        for (size_t i = 0; i < res.size(); ++i) {
            const auto& row = res[i];
            if (i == 0) {
                last_price = row["price"].as<double>();
                last_date = row["change_date"].as<std::string>();
            }
            if (i == res.size() - 1) {
                first_price = row["price"].as<double>();
                first_date = row["change_date"].as<std::string>();
            }
            
            std::string date_str = row["change_date"].as<std::string>();
            std::string date_formatted = date_str.substr(0, 16); // Берем дату и время
            
            std::cout << "📅 " << date_formatted
                      << " | $" << std::fixed << std::setprecision(2) << row["price"].as<double>()
                      << " | " << row["reason"].as<std::string>()
                      << std::endl;
        }
        
        // Выводим статистику
        if (res.size() > 1) {
            double price_change = last_price - first_price;
            double percent_change = (price_change / first_price) * 100;
            
            std::cout << "\n📊 Price Statistics:" << std::endl;
            std::cout << "   First price (" << first_date.substr(0, 10) << "): $" 
                      << std::fixed << std::setprecision(2) << first_price << std::endl;
            std::cout << "   Last price (" << last_date.substr(0, 10) << "): $" 
                      << std::fixed << std::setprecision(2) << last_price << std::endl;
            std::cout << "   Change: $" << std::fixed << std::setprecision(2) << price_change
                      << " (" << std::fixed << std::setprecision(1) << percent_change << "%)" << std::endl;
            std::cout << "   Total price changes: " << res.size() << std::endl;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get price history: " + std::string(e.what()));
    }
}

void CarsDatabase::getDatabaseStatistics() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        // Собираем разные статистики
        std::vector<std::pair<std::string, std::string>> stats;
        
        // Запросы для статистики
        std::vector<std::string> queries = {
            "SELECT 'Total Characters' as name, COUNT(*)::text as value FROM characters",
            "SELECT 'Professional Racers' as name, COUNT(*)::text as value FROM characters WHERE is_professional = TRUE",
            "SELECT 'Amateur Cars' as name, COUNT(*)::text as value FROM characters WHERE is_professional = FALSE",
            "SELECT 'Average Popularity' as name, ROUND(AVG(popularity_rating), 1)::text as value FROM characters",
            "SELECT 'Mattel Toys' as name, COUNT(*)::text as value FROM mattel_toys",
            "SELECT 'Limited Edition Toys' as name, COUNT(*)::text as value FROM mattel_toys WHERE is_limited_edition = TRUE",
            "SELECT 'Out of Stock Toys' as name, COUNT(*)::text as value FROM mattel_toys WHERE stock_quantity = 0",
            "SELECT 'Voice Actors' as name, COUNT(*)::text as value FROM voice_actors",
            "SELECT 'User-Submitted Actors' as name, COUNT(*)::text as value FROM voice_actors WHERE is_user_submitted = TRUE",
            "SELECT 'Pending Approvals' as name, COUNT(*)::text as value FROM voice_actors WHERE is_user_submitted = TRUE AND is_approved = FALSE",
            "SELECT 'Toy Reviews' as name, COUNT(*)::text as value FROM toy_reviews",
            "SELECT 'Average Toy Rating' as name, ROUND(AVG(rating), 2)::text as value FROM toy_reviews",
            "SELECT 'Price History Entries' as name, COUNT(*)::text as value FROM price_history",
            "SELECT 'Movies' as name, COUNT(*)::text as value FROM movies",
            "SELECT 'Races' as name, COUNT(*)::text as value FROM races",
            "SELECT 'Race Results' as name, COUNT(*)::text as value FROM character_movie_race"
        };
        
        for (const auto& query : queries) {
            try {
                pqxx::result res = txn.exec(query);
                if (!res.empty()) {
                    stats.push_back({res[0]["name"].as<std::string>(), res[0]["value"].as<std::string>()});
                }
            } catch (...) {
                // Пропускаем запросы к несуществующим таблицам
            }
        }

        std::cout << "\n" << std::string(60, '=') << std::endl;
        std::cout << "DATABASE STATISTICS" << std::endl;
        std::cout << std::string(60, '=') << std::endl;
        
        // Группируем статистику по категориям
        std::cout << "\n📊 CHARACTERS:" << std::endl;
        for (const auto& stat : stats) {
            if (stat.first.find("Character") != std::string::npos || 
                stat.first.find("Popularity") != std::string::npos ||
                stat.first.find("Racer") != std::string::npos) {
                std::cout << "   " << std::left << std::setw(30) << stat.first 
                          << ": " << stat.second << std::endl;
            }
        }
        
        std::cout << "\n🎮 MATTEL TOYS:" << std::endl;
        for (const auto& stat : stats) {
            if (stat.first.find("Toy") != std::string::npos || 
                stat.first.find("Stock") != std::string::npos) {
                std::cout << "   " << std::left << std::setw(30) << stat.first 
                          << ": " << stat.second << std::endl;
            }
        }
        
        std::cout << "\n🎤 VOICE ACTORS:" << std::endl;
        for (const auto& stat : stats) {
            if (stat.first.find("Actor") != std::string::npos || 
                stat.first.find("Approval") != std::string::npos) {
                std::cout << "   " << std::left << std::setw(30) << stat.first 
                          << ": " << stat.second << std::endl;
            }
        }
        
        std::cout << "\n📈 OTHER:" << std::endl;
        for (const auto& stat : stats) {
            if (stat.first.find("Character") == std::string::npos &&
                stat.first.find("Toy") == std::string::npos &&
                stat.first.find("Actor") == std::string::npos &&
                stat.first.find("Racer") == std::string::npos &&
                stat.first.find("Stock") == std::string::npos &&
                stat.first.find("Popularity") == std::string::npos &&
                stat.first.find("Approval") == std::string::npos) {
                std::cout << "   " << std::left << std::setw(30) << stat.first 
                          << ": " << stat.second << std::endl;
            }
        }
        
        std::cout << "\n" << std::string(60, '-') << std::endl;
        std::cout << "Total statistics items: " << stats.size() << std::endl;
        
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get database statistics: " + std::string(e.what()));
    }
}

void CarsDatabase::showAvailableVoiceActors() {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn);
    try {
        pqxx::result res = txn.exec(
            "SELECT id, name, country, birth_year FROM voice_actors "
            "ORDER BY name"
        );

        std::cout << "\n" << std::string(60, '=') << std::endl;
        std::cout << "AVAILABLE VOICE ACTORS" << std::endl;
        std::cout << std::string(60, '=') << std::endl;
        
        if (res.empty()) {
            std::cout << "No voice actors found in the database." << std::endl;
            return;
        }
        
        for (const auto& row : res) {
            int age = 2024 - row["birth_year"].as<int>();
            std::cout << "ID: " << std::setw(3) << row["id"].as<int>()
                      << " | " << row["name"].as<std::string>()
                      << " (" << row["country"].as<std::string>() 
                      << ", " << age << " years old)" << std::endl;
        }
        
        std::cout << "\nTotal: " << res.size() << " voice actors" << std::endl;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get voice actors: " + std::string(e.what()));
    }
}
