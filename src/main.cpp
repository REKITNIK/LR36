// src/main.cpp
#include "CarsDatabase.h"
#include <iostream>
#include <cstdlib>
#include <limits>

void clearInputBuffer() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void showMenu() {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "CARS UNIVERSE DATABASE MANAGEMENT SYSTEM" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    std::cout << "CHARACTERS:" << std::endl;
    std::cout << "  1. Show all characters with voice actors" << std::endl;
    std::cout << "  2. Find characters by year" << std::endl;
    std::cout << "  3. Count characters by professionalism" << std::endl;
    std::cout << "  4. Add new character" << std::endl;
    std::cout << "  5. Update character model" << std::endl;
    std::cout << "  6. Update character popularity" << std::endl;
    std::cout << "  7. Delete character" << std::endl;
    
    std::cout << "\nVOICE ACTORS:" << std::endl;
    std::cout << "  8. Show actors with character count" << std::endl;
    std::cout << "  9. Add voice actor" << std::endl;
    std::cout << "  10. Show user-submitted actors" << std::endl;
    std::cout << "  11. Approve voice actor" << std::endl;
    std::cout << "\n TOYS:" << std::endl;
    std::cout << "  12. Show catalog" << std::endl;
    std::cout << "  13. Show limited edition toys" << std::endl;
    std::cout << "  14. Show top rated toys" << std::endl;
    std::cout << "  15. Show toys by price" << std::endl;
    std::cout << "  16. Show characters without toys" << std::endl;
    std::cout << "  17. Add new toy" << std::endl;
    std::cout << "  18. Update toy price" << std::endl;
    std::cout << "  19. Add toy review" << std::endl;
    std::cout << "  20. Show price history" << std::endl;
    
    std::cout << "\nREPORTS:" << std::endl;
    std::cout << "  21. Show movies with characters" << std::endl;
    std::cout << "  22. Show race results" << std::endl;
    std::cout << "  23. Find duplicate car models" << std::endl;
    std::cout << "  24. Show database statistics" << std::endl;
    std::cout << "  25. Show table contents" << std::endl;
    
    std::cout << "\n0. Exit" << std::endl;
    std::cout << std::string(60, '-') << std::endl;
    std::cout << "Enter your choice: ";
}

int main() {
    try {
        // Получаем параметры подключения
        const char* dbname = std::getenv("DB_NAME") ? std::getenv("DB_NAME") : "cars_universe";
        const char* user = std::getenv("DB_USER") ? std::getenv("DB_USER") : "postgres";
        const char* password = std::getenv("DB_PASSWORD") ? std::getenv("DB_PASSWORD") : "postgres";
        const char* host = std::getenv("DB_HOST") ? std::getenv("DB_HOST") : "localhost";
        const char* port = std::getenv("DB_PORT") ? std::getenv("DB_PORT") : "5432";
        
        std::string conn_str = "dbname=" + std::string(dbname) +
                              " user=" + std::string(user) +
                              " password=" + std::string(password) +
                              " host=" + std::string(host) +
                              " port=" + std::string(port);
        
        std::cout << "Connecting to database..." << std::endl;
        CarsDatabase db(conn_str);
        
        int choice;
        do {
            showMenu();
            std::cin >> choice;
            clearInputBuffer();
            
            try {
                switch (choice) {
                    // Случаи 1-7 остаются похожими, но с обновленными параметрами
                    case 1:
                        db.getAllCharactersWithActors();
                        break;
                        
                    case 2: {
                        int year;
                        std::cout << "Enter minimum year: ";
                        std::cin >> year;
                        db.findCharactersByYear(year);
                        break;
                    }
                        
                    case 3:
                        db.countCharactersByProfessionalism();
                        break;
                        
                    case 4: {
                        std::string name, model, manufacturer;
                        int year, horsepower, actor_id, popularity;
                        bool is_pro;
                        char pro_char;
    
                        std::cout << "Enter character name: ";
                        std::getline(std::cin, name);
                        std::cout << "Enter car model: ";
                        std::getline(std::cin, model);
                        std::cout << "Enter manufacturer: ";
                        std::getline(std::cin, manufacturer);
                        std::cout << "Enter year: ";
                        std::cin >> year;
                        std::cout << "Enter horsepower: ";
                        std::cin >> horsepower;
                        std::cout << "Is professional? (y/n): ";
                        std::cin >> pro_char;
                        is_pro = (pro_char == 'y' || pro_char == 'Y');
    
    // Обработка voice actor ID
                        std::cout << "Enter voice actor ID (0 for none, or existing ID): ";
                        std::cin >> actor_id;
                        if (actor_id <= 0) {
                                actor_id = 0;  // Устанавливаем 0 для NULL
                        }
    
                        std::cout << "Enter popularity rating (0-100): ";
                        std::cin >> popularity;
                        clearInputBuffer();
    
                        db.addCharacter(name, model, manufacturer, year, is_pro, 
                                           horsepower, actor_id, popularity);
                        break;
                    }
                        
                    case 5: {
                        int id;
                        std::string model;
                        std::cout << "Enter character ID to update: ";
                        std::cin >> id;
                        clearInputBuffer();
                        std::cout << "Enter new model: ";
                        std::getline(std::cin, model);
                        
                        db.updateCharacterModel(id, model);
                        break;
                    }
                        
                    case 6: {
                        int id, rating;
                        std::cout << "Enter character ID: ";
                        std::cin >> id;
                        std::cout << "Enter new popularity rating (0-100): ";
                        std::cin >> rating;
                        clearInputBuffer();
                        
                        db.updateCharacterPopularity(id, rating);
                        break;
                    }
                        
                    case 7: {
                        int id;
                        std::cout << "Enter character ID to delete: ";
                        std::cin >> id;
                        
                        std::cout << "Are you sure? This will delete all related data! (y/n): ";
                        char confirm;
                        std::cin >> confirm;
                        clearInputBuffer();
                        if (confirm == 'y' || confirm == 'Y') {
                            db.deleteCharacter(id);
                        }
                        break;
                    }
                        
                    case 8:
                        db.getActorsWithCharacterCount();
                        break;
                        
                    case 9: {
                        std::string name, country;
                        int birth_year;
                        char user_submitted;
                        
                        std::cout << "Enter actor name: ";
                        std::getline(std::cin, name);
                        std::cout << "Enter country: ";
                        std::getline(std::cin, country);
                        std::cout << "Enter birth year: ";
                        std::cin >> birth_year;
                        std::cout << "User submitted? (y/n): ";
                        std::cin >> user_submitted;
                        clearInputBuffer();
                        
                        if (user_submitted == 'y' || user_submitted == 'Y') {
                            std::string submitted_by;
                            std::cout << "Enter your username: ";
                            std::getline(std::cin, submitted_by);
                            db.addVoiceActor(name, country, birth_year, true, submitted_by);
                        } else {
                            db.addVoiceActor(name, country, birth_year);
                        }
                        break;
                    }
                        
                    case 10: {
                        char pending;
                        std::cout << "Show pending only? (y/n): ";
                        std::cin >> pending;
                        clearInputBuffer();
                        db.getUserSubmittedActors(pending == 'y' || pending == 'Y');
                        break;
                    }
                        
                    case 11: {
                        int id;
                        std::cout << "Enter actor ID to approve: ";
                        std::cin >> id;
                        clearInputBuffer();
                        db.approveVoiceActor(id);
                        break;
                    }
                        
                    case 12:
                        db.getToyCatalog();
                        break;
                        
                    case 13:
                        db.getLimitedEditionToys();
                        break;
                        
                    case 14:
                        db.getTopRatedToys();
                        break;
                        
                    case 15: {
                        double min_price, max_price;
                        std::cout << "Enter minimum price: $";
                        std::cin >> min_price;
                        std::cout << "Enter maximum price: $";
                        std::cin >> max_price;
                        clearInputBuffer();
                        db.getToysByPriceRange(min_price, max_price);
                        break;
                    }
                        
                    case 16:
                        db.getCharactersWithoutToys();
                        break;
                        
                    case 17: {
                        int char_id, release_year, stock;
                        std::string product_code, toy_name, scale;
                        double retail_price, market_price;
                        char limited;
                        
                        std::cout << "Enter character ID: ";
                        std::cin >> char_id;
                        clearInputBuffer();
                        std::cout << "Enter product code: ";
                        std::getline(std::cin, product_code);
                        std::cout << "Enter toy name: ";
                        std::getline(std::cin, toy_name);
                        std::cout << "Enter scale (e.g., 1:64): ";
                        std::getline(std::cin, scale);
                        std::cout << "Enter release year: ";
                        std::cin >> release_year;
                        std::cout << "Enter retail price: $";
                        std::cin >> retail_price;
                        std::cout << "Enter market price: $";
                        std::cin >> market_price;
                        std::cout << "Limited edition? (y/n): ";
                        std::cin >> limited;
                        std::cout << "Enter stock quantity: ";
                        std::cin >> stock;
                        clearInputBuffer();
                        
                        db.addToy(char_id, product_code, toy_name, scale, release_year,
                                 retail_price, market_price, 
                                 limited == 'y' || limited == 'Y', stock);
                        break;
                    }
                        
                    case 18: {
                        int toy_id;
                        double new_price;
                        std::string reason;
                        
                        std::cout << "Enter toy ID: ";
                        std::cin >> toy_id;
                        clearInputBuffer();
                        std::cout << "Enter new price: $";
                        std::cin >> new_price;
                        clearInputBuffer();
                        std::cout << "Enter reason (optional): ";
                        std::getline(std::cin, reason);
                        
                        db.updateToyPrice(toy_id, new_price, reason);
                        break;
                    }
                        
                    case 19: {
                        int toy_id, rating;
                        std::string username, review_text;
                        char verified;
                        
                        std::cout << "Enter toy ID: ";
                        std::cin >> toy_id;
                        clearInputBuffer();
                        std::cout << "Enter your username: ";
                        std::getline(std::cin, username);
                        std::cout << "Enter rating (1-5): ";
                        std::cin >> rating;
                        clearInputBuffer();
                        std::cout << "Enter review text: ";
                        std::getline(std::cin, review_text);
                        std::cout << "Verified purchase? (y/n): ";
                        std::cin >> verified;
                        clearInputBuffer();
                        
                        db.addToyReview(toy_id, username, rating, review_text, 
                                       verified == 'y' || verified == 'Y');
                        break;
                    }
                        
                    case 20: {
                        int toy_id;
                        std::cout << "Enter toy ID: ";
                        std::cin >> toy_id;
                        clearInputBuffer();
                        db.getPriceHistory(toy_id);
                        break;
                    }
                        
                    case 21:
                        db.getMoviesWithCharacters();
                        break;
                        
                    case 22:
                        db.getRaceResults();
                        break;
                        
                    case 23:
                        db.findDuplicateModels();
                        break;
                        
                    case 24:
                        db.getDatabaseStatistics();
                        break;
                        
                    case 25: {
                        std::string table;
                        std::cout << "Enter table name: ";
                        std::getline(std::cin, table);
                        db.printTable(table);
                        break;
                    }
                        
                    case 0:
                        std::cout << "Goodbye!" << std::endl;
                        break;
                        
                    default:
                        std::cout << "Invalid choice! Please try again." << std::endl;
                }
            } catch (const std::exception& e) {
                std::cerr << "\n❌ Error: " << e.what() << std::endl;
            }
            
            if (choice != 0) {
                std::cout << "\nPress Enter to continue...";
                std::cin.get();
            }
            
        } while (choice != 0);
        
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Connection Error: " << e.what() << std::endl;
        std::cerr << "\nTroubleshooting tips:" << std::endl;
        std::cerr << "1. Make sure PostgreSQL is running" << std::endl;
        std::cerr << "2. Check environment variables: DB_NAME, DB_USER, DB_PASSWORD" << std::endl;
        std::cerr << "3. Create database: CREATE DATABASE cars_universe;" << std::endl;
        std::cerr << "4. Make sure libpqxx is installed" << std::endl;
        return 1;
    }
    
    return 0;
}
