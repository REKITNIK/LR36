-- queries_cars_universe.sql
-- 10 запросов к базе данных Cars Universe

-- 1. ПРОСТОЙ SELECT с WHERE: Все персонажи с рейтингом популярности выше 80
SELECT name, model, manufacturer, popularity_rating
FROM characters
WHERE popularity_rating > 80
ORDER BY popularity_rating DESC;

-- 2. JOIN с WHERE: Игрушки с их персонажами и голосовыми актерами (только утвержденные актеры)
SELECT 
    mt.toy_name,
    c.name as character_name,
    c.model,
    va.name as voice_actor,
    mt.current_market_price,
    mt.stock_quantity
FROM mattel_toys mt
JOIN characters c ON mt.character_id = c.id
LEFT JOIN voice_actors va ON c.voice_actor_id = va.id
WHERE mt.stock_quantity > 0 
    AND (va.is_approved IS NULL OR va.is_approved = TRUE)
ORDER BY mt.current_market_price DESC;

-- 3. JOIN с GROUP BY и агрегатной функцией: Средняя цена игрушек по производителю персонажей
SELECT 
    c.manufacturer,
    COUNT(mt.id) as total_toys,
    ROUND(AVG(mt.current_market_price), 2) as avg_price,
    MIN(mt.current_market_price) as min_price,
    MAX(mt.current_market_price) as max_price
FROM mattel_toys mt
JOIN characters c ON mt.character_id = c.id
GROUP BY c.manufacturer
HAVING COUNT(mt.id) >= 1
ORDER BY avg_price DESC;

-- 4. LEFT JOIN и подзапрос: Персонажи, у которых нет игрушек Mattel
SELECT 
    c.name,
    c.model,
    c.manufacturer,
    c.year,
    c.popularity_rating
FROM characters c
LEFT JOIN mattel_toys mt ON c.id = mt.character_id
WHERE mt.id IS NULL
    AND c.popularity_rating > 50
ORDER BY c.popularity_rating DESC;

-- 5. Сложный JOIN с несколькими таблицами: Участие персонажей в фильмах и гонках
SELECT 
    m.title as movie,
    r.name as race_name,
    r.location,
    c.name as character_name,
    cmr.position as finish_position,
    r.prize_money
FROM character_movie_race cmr
JOIN movies m ON cmr.movie_id = m.id
JOIN races r ON cmr.race_id = r.id
JOIN characters c ON cmr.character_id = c.id
WHERE m.release_year > 2006
    AND cmr.position <= 3
ORDER BY m.title, r.name, cmr.position;

-- 6. ОБНОВЛЕНИЕ с WHERE: Увеличить цену на 10% для ограниченных изданий с низким остатком
UPDATE mattel_toys
SET current_market_price = current_market_price * 1.10
WHERE is_limited_edition = TRUE 
    AND stock_quantity < 10
RETURNING 
    id, 
    toy_name, 
    current_market_price as new_price,
    stock_quantity;

-- 7. УДАЛЕНИЕ с подзапросом: Удалить неподтвержденные пользовательские голосовые актеры старше 1 месяца
DELETE FROM voice_actors
WHERE is_user_submitted = TRUE 
    AND is_approved = FALSE
    AND submission_date < CURRENT_TIMESTAMP - INTERVAL '1 month'
RETURNING 
    name, 
    country, 
    submitted_by,
    submission_date;

-- 8. JOIN с агрегатной функцией и HAVING: Фильмы с количеством персонажей больше среднего
SELECT 
    m.title,
    m.release_year,
    COUNT(DISTINCT cmr.character_id) as character_count,
    ROUND(AVG(c.popularity_rating), 2) as avg_popularity
FROM movies m
JOIN character_movie_race cmr ON m.id = cmr.movie_id
JOIN characters c ON cmr.character_id = c.id
GROUP BY m.id, m.title, m.release_year
HAVING COUNT(DISTINCT cmr.character_id) > (
    SELECT AVG(character_count)
    FROM (
        SELECT movie_id, COUNT(DISTINCT character_id) as character_count
        FROM character_movie_race
        GROUP BY movie_id
    ) subquery
)
ORDER BY character_count DESC;

-- 9. Сложный запрос с UNION: Объединение данных об игрушках и отзывах
SELECT 
    'Toy Info' as data_type,
    mt.product_code,
    mt.toy_name,
    mt.current_market_price as price_value,
    NULL as rating,
    mt.last_price_update as relevant_date
FROM mattel_toys mt
WHERE mt.current_market_price > 20.00

UNION ALL

SELECT 
    'Review Info' as data_type,
    mt.product_code,
    mt.toy_name,
    NULL as price_value,
    tr.rating,
    tr.review_date as relevant_date
FROM toy_reviews tr
JOIN mattel_toys mt ON tr.toy_id = mt.id
WHERE tr.rating >= 4

ORDER BY relevant_date DESC, data_type;

-- 10. Оконная функция + JOIN: Рейтинг игрушек по ценам в пределах их масштаба
SELECT 
    mt.toy_name,
    mt.scale,
    mt.current_market_price,
    c.name as character_name,
    RANK() OVER (PARTITION BY mt.scale ORDER BY mt.current_market_price DESC) as price_rank_in_scale,
    ROUND(AVG(mt.current_market_price) OVER (PARTITION BY mt.scale), 2) as avg_price_in_scale,
    CASE 
        WHEN mt.current_market_price > AVG(mt.current_market_price) OVER (PARTITION BY mt.scale) THEN 'Above average'
        ELSE 'Below or average'
    END as price_category
FROM mattel_toys mt
JOIN characters c ON mt.character_id = c.id
WHERE mt.scale IS NOT NULL
ORDER BY mt.scale, price_rank_in_scale;

-- 11. ДОПОЛНИТЕЛЬНЫЙ сложный аналитический запрос: Анализ динамики цен игрушек
SELECT 
    mt.toy_name,
    c.name as character_name,
    ph.price as current_price,
    (SELECT price FROM price_history WHERE toy_id = mt.id ORDER BY change_date LIMIT 1) as original_price,
    ph.price - (SELECT price FROM price_history WHERE toy_id = mt.id ORDER BY change_date LIMIT 1) as price_increase,
    ROUND(((ph.price - (SELECT price FROM price_history WHERE toy_id = mt.id ORDER BY change_date LIMIT 1)) / 
           (SELECT price FROM price_history WHERE toy_id = mt.id ORDER BY change_date LIMIT 1) * 100), 2) as price_increase_percent,
    COUNT(DISTINCT tr.id) as review_count,
    ROUND(AVG(tr.rating), 2) as avg_rating
FROM mattel_toys mt
JOIN characters c ON mt.character_id = c.id
JOIN price_history ph ON mt.id = ph.toy_id
LEFT JOIN toy_reviews tr ON mt.id = tr.toy_id
WHERE ph.change_date = (SELECT MAX(change_date) FROM price_history WHERE toy_id = mt.id)
    AND ph.price IS NOT NULL
GROUP BY mt.id, mt.toy_name, c.name, ph.price
HAVING COUNT(DISTINCT tr.id) > 0 OR mt.is_limited_edition = TRUE
ORDER BY price_increase_percent DESC;
