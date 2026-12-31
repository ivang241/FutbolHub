
-- Evitar competiciones duplicadas dentro del mismo país.
CREATE UNIQUE INDEX IF NOT EXISTS
    uq_competitions_country_name
ON competitions(country_id, name COLLATE NOCASE);

-- Una competición solo puede tener una temporada actual.
CREATE UNIQUE INDEX IF NOT EXISTS
    uq_seasons_one_current
ON seasons(competition_id)
WHERE is_current = 1;

-- Facilitar las consultas de temporadas actuales.
CREATE INDEX IF NOT EXISTS
    idx_seasons_current
ON seasons(competition_id, is_current);
