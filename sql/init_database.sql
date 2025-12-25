-- init_database_fixed.sql
-- Сначала удаляем все таблицы если они существуют
DROP TABLE IF EXISTS price_history CASCADE;
DROP TABLE IF EXISTS toy_reviews CASCADE;
DROP TABLE IF EXISTS character_movie_race CASCADE;
DROP TABLE IF EXISTS mattel_toys CASCADE;
DROP TABLE IF EXISTS characters CASCADE;
DROP TABLE IF EXISTS races CASCADE;
DROP TABLE IF EXISTS movies CASCADE;
DROP TABLE IF EXISTS voice_actors CASCADE;

-- Таблица актеров озвучки (без не-ASCII символов)
CREATE TABLE voice_actors (
    id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    country VARCHAR(50) DEFAULT 'USA',
    birth_year INT CHECK (birth_year > 1900 AND birth_year <= EXTRACT(YEAR FROM CURRENT_DATE)),
    is_user_submitted BOOLEAN DEFAULT FALSE,
    submitted_by VARCHAR(100),
    submission_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    is_approved BOOLEAN DEFAULT TRUE
);

-- Таблица фильмов
CREATE TABLE movies (
    id SERIAL PRIMARY KEY,
    title VARCHAR(150) NOT NULL,
    release_year INT CHECK (release_year > 1990 AND release_year <= EXTRACT(YEAR FROM CURRENT_DATE)),
    director VARCHAR(100),
    box_office DECIMAL(15,2)
);

-- Таблица гонок
CREATE TABLE races (
    id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL UNIQUE,
    location VARCHAR(100),
    prize_money DECIMAL(15,2) DEFAULT 0.00 CHECK (prize_money >= 0),
    track_length_km DECIMAL(6,2)
);

-- Таблица персонажей
CREATE TABLE characters (
    id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    model VARCHAR(50) NOT NULL,
    manufacturer VARCHAR(50),
    year INT CHECK (year > 1900 AND year <= EXTRACT(YEAR FROM CURRENT_DATE)),
    is_professional BOOLEAN DEFAULT FALSE,
    horsepower INT CHECK (horsepower > 0),
    voice_actor_id INT,
    popularity_rating INT DEFAULT 0 CHECK (popularity_rating >= 0 AND popularity_rating <= 100),
    CONSTRAINT fk_voice_actor 
        FOREIGN KEY (voice_actor_id) 
        REFERENCES voice_actors(id) 
        ON DELETE SET NULL
);

-- Таблица игрушек Mattel 
CREATE TABLE mattel_toys (
    id SERIAL PRIMARY KEY,
    character_id INT NOT NULL,  -- Убрали UNIQUE здесь
    product_code VARCHAR(20) NOT NULL UNIQUE,
    toy_name VARCHAR(150) NOT NULL,
    scale VARCHAR(20),
    release_year INT CHECK (release_year >= 2006),
    retail_price DECIMAL(8,2) NOT NULL CHECK (retail_price > 0),
    current_market_price DECIMAL(8,2) CHECK (current_market_price > 0),
    is_limited_edition BOOLEAN DEFAULT FALSE,
    stock_quantity INT DEFAULT 0 CHECK (stock_quantity >= 0),
    last_price_update TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_character_toy 
        FOREIGN KEY (character_id) 
        REFERENCES characters(id) 
        ON DELETE CASCADE
);

-- Связующая таблица
CREATE TABLE character_movie_race (
    character_id INT NOT NULL,
    movie_id INT NOT NULL,
    race_id INT NOT NULL,
    position INT CHECK (position > 0),
    PRIMARY KEY (character_id, movie_id, race_id),
    CONSTRAINT fk_character 
        FOREIGN KEY (character_id) 
        REFERENCES characters(id) 
        ON DELETE CASCADE,
    CONSTRAINT fk_movie 
        FOREIGN KEY (movie_id) 
        REFERENCES movies(id) 
        ON DELETE CASCADE,
    CONSTRAINT fk_race 
        FOREIGN KEY (race_id) 
        REFERENCES races(id) 
        ON DELETE CASCADE
);

-- Таблица отзывов об игрушках
CREATE TABLE toy_reviews (
    id SERIAL PRIMARY KEY,
    toy_id INT NOT NULL,
    username VARCHAR(50) NOT NULL,
    rating INT CHECK (rating >= 1 AND rating <= 5),
    review_text TEXT,
    review_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    is_verified_purchase BOOLEAN DEFAULT FALSE,
    CONSTRAINT fk_toy_review 
        FOREIGN KEY (toy_id) 
        REFERENCES mattel_toys(id) 
        ON DELETE CASCADE
);

-- Таблица истории цен
CREATE TABLE price_history (
    id SERIAL PRIMARY KEY,
    toy_id INT NOT NULL,
    price DECIMAL(8,2) NOT NULL CHECK (price > 0),
    change_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    reason VARCHAR(100),
    CONSTRAINT fk_toy_price 
        FOREIGN KEY (toy_id) 
        REFERENCES mattel_toys(id) 
        ON DELETE CASCADE
);

-- Создание индексов
CREATE INDEX idx_characters_name ON characters(name);
CREATE INDEX idx_characters_year ON characters(year);
CREATE INDEX idx_characters_voice_actor ON characters(voice_actor_id);
CREATE INDEX idx_characters_popularity ON characters(popularity_rating);
CREATE INDEX idx_movies_title ON movies(title);
CREATE INDEX idx_movies_year ON movies(release_year);
CREATE INDEX idx_races_name ON races(name);
CREATE INDEX idx_mattel_toys_character ON mattel_toys(character_id);
CREATE INDEX idx_mattel_toys_price ON mattel_toys(current_market_price);
CREATE INDEX idx_mattel_toys_code ON mattel_toys(product_code);
CREATE INDEX idx_cmr_character ON character_movie_race(character_id);
CREATE INDEX idx_cmr_movie ON character_movie_race(movie_id);
CREATE INDEX idx_cmr_race ON character_movie_race(race_id);
CREATE INDEX idx_toy_reviews_toy ON toy_reviews(toy_id);
CREATE INDEX idx_toy_reviews_rating ON toy_reviews(rating);
CREATE INDEX idx_voice_actors_user_submitted ON voice_actors(is_user_submitted);

-- Заполнение тестовыми данными

-- Актеры озвучки (только ASCII символы)
INSERT INTO voice_actors (name, country, birth_year) VALUES
('Owen Wilson', 'USA', 1968),
('Larry the Cable Guy', 'USA', 1963),
('Bonnie Hunt', 'USA', 1964),
('Tony Shalhoub', 'USA', 1953),
('John Ratzenberger', 'USA', 1947),
('Michael Keaton', 'USA', 1951),
('Eddie Izzard', 'UK', 1962);

-- Фильмы
INSERT INTO movies (title, release_year, director, box_office) VALUES
('Cars', 2006, 'John Lasseter', 461983149.00),
('Cars 2', 2011, 'John Lasseter', 559852396.00),
('Cars 3', 2017, 'Brian Fee', 383930656.00);

-- Гонки
INSERT INTO races (name, location, prize_money, track_length_km) VALUES
('Piston Cup', 'California', 1000000.00, 2.5),
('World Grand Prix', 'Japan', 2500000.00, 3.8),
('Florida 500', 'Florida', 750000.00, 2.1),
('Dinoco 400', 'Texas', 500000.00, 2.8),
('Radiator Springs Grand Prix', 'Arizona', 300000.00, 1.9);

-- Персонажи
INSERT INTO characters (name, model, manufacturer, year, horsepower, is_professional, voice_actor_id, popularity_rating) VALUES
('Lightning McQueen', 'Corvette C6', 'Chevrolet', 2002, 400, true, 1, 95),
('Chick Hicks', 'Buick Regal', 'Buick', 1977, 185, true, NULL, 65),
('Strip Weathers', 'Oldsmobile Delta 88', 'Oldsmobile', 1970, 210, true, NULL, 75),
('Cruz Ramirez', 'Chevrolet Camaro', 'Chevrolet', 2016, 455, true, NULL, 85),
('Jackson Storm', 'Next-Gen Stock Car', 'Pixar Motors', 2017, 700, true, NULL, 80),
('Mater', 'International Harvester L-170', 'International Harvester', 1956, 98, false, 2, 90),
('Sally Carrera', 'Porsche 911 Carrera', 'Porsche', 2002, 320, false, 3, 88),
('Luigi', 'Fiat 500', 'Fiat', 1957, 23, false, 4, 70),
('Guido', 'Isotta Fraschini forklift', 'Isotta Fraschini', 2002, 85, false, 5, 68),
('Doc Hudson', 'Hudson Hornet', 'Hudson', 1951, 135, false, NULL, 92),
('Ramone', 'Chevrolet Impala Lowrider', 'Chevrolet', 1959, 250, false, NULL, 75),
('Flo', 'Showroom Motorama', 'GM Motorama', 1957, 180, false, NULL, 72),
('Finn McMissile', 'AMC Pacer', 'AMC', 1977, 110, true, 6, 82),
('Holley Shiftwell', 'Velorum', 'Pixar Motors', 2011, 350, false, NULL, 78),
('Professor Z', 'Zundapp Janus', 'Zundapp', 1958, 30, false, 7, 60);

-- Игрушки Mattel 
INSERT INTO mattel_toys (character_id, product_code, toy_name, scale, release_year, retail_price, current_market_price, is_limited_edition, stock_quantity) VALUES
(1, 'MAT001', 'Lightning McQueen Action Figure', '1:55', 2006, 12.99, 24.99, false, 50),
(1, 'MAT002', 'Lightning McQueen Collector Edition', '1:24', 2007, 39.99, 89.99, true, 10),  
(2, 'MAT003', 'Chick Hicks Toy Car', '1:55', 2006, 9.99, 14.99, false, 25),
(6, 'MAT004', 'Mater with Tow Hook', '1:55', 2006, 11.99, 29.99, false, 30),
(7, 'MAT005', 'Sally Carrera Glitter Edition', '1:55', 2006, 13.99, 34.99, true, 5),
(10, 'MAT006', 'Doc Hudson Classic', '1:55', 2006, 10.99, 49.99, true, 3),
(4, 'MAT007', 'Cruz Ramirez Training Version', '1:55', 2017, 14.99, 19.99, false, 40),
(5, 'MAT008', 'Jackson Storm Next-Gen', '1:55', 2017, 14.99, 17.99, false, 35);

-- Отзывы об игрушках (проверяем что toy_id существует)
INSERT INTO toy_reviews (toy_id, username, rating, review_text, is_verified_purchase) VALUES
(1, 'car_lover_88', 5, 'Excellent quality! My son loves it.', true),
(1, 'collector_42', 4, 'Good detail for the price.', true),
(4, 'mater_fan', 5, 'Tow hook works great! Very durable.', true),
(5, 'sally_fan', 5, 'The glitter effect is beautiful! Limited edition worth it.', true),
(6, 'classic_collector', 5, 'Perfect replica of Doc Hudson. Highly recommended!', true),
(7, 'training_pro', 4, 'Good for recreating training scenes from Cars 3.', false);

-- История цен (проверяем что toy_id существует)
INSERT INTO price_history (toy_id, price, reason) VALUES
(1, 12.99, 'Initial retail price'),
(1, 15.99, 'First price increase'),
(1, 19.99, 'Increased demand'),
(1, 24.99, 'Current market value'),
(6, 10.99, 'Initial retail price'),
(6, 24.99, 'Discontinued - price increase'),
(6, 34.99, 'Collector item demand'),
(6, 49.99, 'Rare item - current price');

-- Связи персонажей с фильмами и гонками (проверяем что character_id существует)
INSERT INTO character_movie_race (character_id, movie_id, race_id, position) VALUES
(1, 1, 1, 1),
(2, 1, 1, 2),
(3, 1, 1, 3),
(1, 1, 3, 2),
(6, 1, 5, 1),
(1, 2, 2, 3),
(13, 2, 2, 1),
(14, 2, 2, 2),
(1, 3, 1, 1),
(4, 3, 1, 2),
(5, 3, 4, 1),
(1, 3, 4, 3);

-- Пользовательские актеры
INSERT INTO voice_actors (name, country, birth_year, is_user_submitted, submitted_by, is_approved) VALUES
('John Smith', 'Canada', 1985, true, 'user123', false),
('Maria Garcia', 'Spain', 1990, true, 'cars_fan', true),
('David Chen', 'China', 1988, true, 'collector_99', false);

-- Создание представлений
CREATE OR REPLACE VIEW toy_catalog AS
SELECT 
    c.name as character_name,
    c.model,
    c.manufacturer,
    c.year as car_year,
    c.popularity_rating,
    va.name as voice_actor,
    mt.toy_name,
    mt.product_code,
    mt.scale,
    mt.retail_price,
    mt.current_market_price,
    mt.is_limited_edition,
    mt.stock_quantity,
    ROUND(((mt.current_market_price - mt.retail_price) / mt.retail_price * 100), 2) as price_change_percent,
    CASE 
        WHEN mt.current_market_price > mt.retail_price * 1.5 THEN 'High demand'
        WHEN mt.current_market_price < mt.retail_price * 0.8 THEN 'Sale'
        ELSE 'Stable price'
    END as price_status
FROM mattel_toys mt
JOIN characters c ON mt.character_id = c.id
LEFT JOIN voice_actors va ON c.voice_actor_id = va.id
WHERE mt.stock_quantity > 0 OR mt.is_limited_edition = TRUE;

CREATE OR REPLACE VIEW user_submitted_voice_actors AS
SELECT 
    id,
    name,
    country,
    birth_year,
    submitted_by,
    submission_date
FROM voice_actors
WHERE is_user_submitted = TRUE AND is_approved = TRUE;

-- Функции
CREATE OR REPLACE FUNCTION add_user_voice_actor(
    p_name VARCHAR(100),
    p_country VARCHAR(50),
    p_birth_year INT,
    p_submitted_by VARCHAR(100)
)
RETURNS INTEGER AS $$
DECLARE
    new_id INTEGER;
BEGIN
    IF p_birth_year < 1900 OR p_birth_year > EXTRACT(YEAR FROM CURRENT_DATE) THEN
        RAISE EXCEPTION 'Invalid birth year';
    END IF;
    
    INSERT INTO voice_actors (name, country, birth_year, is_user_submitted, submitted_by, is_approved)
    VALUES (p_name, p_country, p_birth_year, TRUE, p_submitted_by, FALSE)
    RETURNING id INTO new_id;
    
    RETURN new_id;
END;
$$ LANGUAGE plpgsql;

CREATE OR REPLACE FUNCTION update_toy_price(
    p_toy_id INT,
    p_new_price DECIMAL(8,2),
    p_reason VARCHAR(100)
)
RETURNS VOID AS $$
BEGIN
    IF NOT EXISTS (SELECT 1 FROM mattel_toys WHERE id = p_toy_id) THEN
        RAISE EXCEPTION 'Toy with ID % not found', p_toy_id;
    END IF;
    
    IF p_new_price <= 0 THEN
        RAISE EXCEPTION 'Price must be positive';
    END IF;
    
    INSERT INTO price_history (toy_id, price, reason)
    SELECT id, current_market_price, 'History before change'
    FROM mattel_toys 
    WHERE id = p_toy_id;
    
    UPDATE mattel_toys 
    SET 
        current_market_price = p_new_price,
        last_price_update = CURRENT_TIMESTAMP
    WHERE id = p_toy_id;
    
    INSERT INTO price_history (toy_id, price, reason)
    VALUES (p_toy_id, p_new_price, p_reason);
    
END;
$$ LANGUAGE plpgsql;

-- Триггер
CREATE OR REPLACE FUNCTION log_price_change()
RETURNS TRIGGER AS $$
BEGIN
    IF OLD.current_market_price IS DISTINCT FROM NEW.current_market_price THEN
        INSERT INTO price_history (toy_id, price, reason)
        VALUES (NEW.id, NEW.current_market_price, 'Automatic update');
    END IF;
    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trigger_log_price_change
AFTER UPDATE OF current_market_price ON mattel_toys
FOR EACH ROW
EXECUTE FUNCTION log_price_change();

-- Вывод информации
DO $$
BEGIN
    RAISE NOTICE 'Database created and populated successfully!';
    RAISE NOTICE 'Tables created:';
    RAISE NOTICE '  voice_actors: %', (SELECT COUNT(*) FROM voice_actors);
    RAISE NOTICE '  movies: %', (SELECT COUNT(*) FROM movies);
    RAISE NOTICE '  races: %', (SELECT COUNT(*) FROM races);
    RAISE NOTICE '  characters: %', (SELECT COUNT(*) FROM characters);
    RAISE NOTICE '  mattel_toys: %', (SELECT COUNT(*) FROM mattel_toys);
    RAISE NOTICE '  toy_reviews: %', (SELECT COUNT(*) FROM toy_reviews);
    RAISE NOTICE '  price_history: %', (SELECT COUNT(*) FROM price_history);
    RAISE NOTICE '  character_movie_race: %', (SELECT COUNT(*) FROM character_movie_race);
END $$;
