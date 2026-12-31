
-- FutbolHub
-- Migracion 005: clasificacion por confederaciones.

ALTER TABLE competitions
ADD COLUMN confederation TEXT;

-- UEFA
UPDATE competitions
SET confederation = 'UEFA'
WHERE country_id IS NULL
AND name IN (
    'UEFA Champions League',
    'UEFA Europa League',
    'UEFA Conference League',
    'UEFA Super Cup'
);

-- CONMEBOL
UPDATE competitions
SET confederation = 'CONMEBOL'
WHERE country_id IS NULL
AND name IN (
    'CONMEBOL Libertadores',
    'CONMEBOL Sudamericana',
    'Recopa Sudamericana'
);

-- CONCACAF
UPDATE competitions
SET confederation = 'CONCACAF'
WHERE country_id IS NULL
AND name IN (
    'CONCACAF Champions Cup',
    'Leagues Cup'
);

-- FIFA
UPDATE competitions
SET confederation = 'FIFA'
WHERE country_id IS NULL
AND name IN (
    'FIFA Club World Cup',
    'FIFA Intercontinental Cup'
);

-- Indice para consultar las competiciones por confederacion.
CREATE INDEX idx_competitions_confederation
ON competitions(confederation);
