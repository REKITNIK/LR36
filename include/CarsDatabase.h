#ifndef CARSDATABASE_H
#define CARSDATABASE_H

#include <string>
#include <iostream>
#include <iomanip>
#include <vector>

// Предварительное объявление для избежания зависимости от pqxx в заголовочном файле
namespace pqxx {
    class connection;
}

class CarsDatabase {
private:
    pqxx::connection* conn;  // Используем указатель
    
public:
    CarsDatabase(const std::string& conn_str);
    ~CarsDatabase();  // Деструктор для очистки соединения
    
    // Отключаем копирование
    CarsDatabase(const CarsDatabase&) = delete;
    CarsDatabase& operator=(const CarsDatabase&) = delete;
    
    // Основные операции с персонажами
    void addCharacter(const std::string& name, const std::string& model, 
                     const std::string& manufacturer, int year, 
                     bool is_professional, int horsepower, 
                     int voice_actor_id = 0, int popularity_rating = 0);
    void updateCharacterModel(int character_id, const std::string& new_model);
    void updateCharacterPopularity(int character_id, int new_rating);
    void deleteCharacter(int character_id);
    
    // Операции с игрушками Mattel
    void addToy(int character_id, const std::string& product_code, 
               const std::string& toy_name, const std::string& scale,
               int release_year, double retail_price, 
               double market_price, bool is_limited_edition = false, 
               int stock_quantity = 0);
    void updateToyPrice(int toy_id, double new_price, const std::string& reason = "");
    void addToyReview(int toy_id, const std::string& username, 
                     int rating, const std::string& review_text, 
                     bool is_verified = false);
    
    // Операции с актёрами озвучки
    void addVoiceActor(const std::string& name, const std::string& country, 
                      int birth_year, bool is_user_submitted = false,
                      const std::string& submitted_by = "");
    void approveVoiceActor(int actor_id);
    
    // Отчёты и аналитика
    void getAllCharactersWithActors();
    void findCharactersByYear(int min_year);
    void countCharactersByProfessionalism();
    void getActorsWithCharacterCount();
    void getMoviesWithCharacters();
    void findDuplicateModels();
    void getRaceResults();
    
    // Отчёты по игрушкам
    void getToyCatalog();
    void getToysByPriceRange(double min_price, double max_price);
    void getLimitedEditionToys();
    void getTopRatedToys(int limit = 10);
    void getPriceHistory(int toy_id);
    void getCharactersWithoutToys();
    
    // Общие утилиты
    void printTable(const std::string& table_name);
    void getUserSubmittedActors(bool pending_only = false);
    
    // Статистика
    void getDatabaseStatistics();
    
    // Вспомогательные методы
    bool isConnected() const;
    void showAvailableVoiceActors();
private:
    // Вспомогательный метод для выполнения запросов
    template<typename... Args>
    void executeQuery(const std::string& query, Args&&... args);
};

#endif
