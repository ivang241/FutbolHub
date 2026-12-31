
-- ============================================================
-- FUTBOLHUB
-- Migracion 004: catalogo inicial de competiciones
-- ============================================================
--
-- Tipos:
-- 0 = Liga
-- 1 = Copa nacional
-- 2 = Copa de liga
-- 3 = Supercopa
-- 4 = Internacional
--
-- Estados:
-- 0 = Activa
-- 1 = Inactiva
-- 2 = Historica
--
-- Se conservan las competiciones existentes.
-- Las competiciones internacionales utilizan country_id NULL.
-- ============================================================

CREATE TEMP TABLE IF NOT EXISTS catalog_competitions (
    country_code TEXT,
    name TEXT NOT NULL,
    type INTEGER NOT NULL,
    division INTEGER NOT NULL DEFAULT 0,
    status INTEGER NOT NULL DEFAULT 0,
    season TEXT NOT NULL
);

DELETE FROM catalog_competitions;

INSERT INTO catalog_competitions
(country_code, name, type, division, status, season)
VALUES

-- ============================================================
-- EUROPA
-- ============================================================

-- INGLATERRA
('GB', 'National League', 0, 5, 0, '2026-2027'),
('GB', 'National League North', 0, 6, 0, '2026-2027'),
('GB', 'National League South', 0, 6, 0, '2026-2027'),

-- ESPAÑA
('ES', 'Segunda Federación', 0, 4, 0, '2026-2027'),
('ES', 'Tercera Federación', 0, 5, 0, '2026-2027'),

-- ALEMANIA
('DE', 'Regionalliga', 0, 4, 0, '2026-2027'),
('DE', 'DFL-Supercup', 3, 0, 0, '2026-2027'),

-- ITALIA
('IT', 'Serie A', 0, 1, 0, '2026-2027'),
('IT', 'Serie B', 0, 2, 0, '2026-2027'),
('IT', 'Serie C', 0, 3, 0, '2026-2027'),
('IT', 'Coppa Italia', 1, 0, 0, '2026-2027'),
('IT', 'Supercoppa Italiana', 3, 0, 0, '2026-2027'),

-- FRANCIA
('FR', 'Ligue 1', 0, 1, 0, '2026-2027'),
('FR', 'Ligue 2', 0, 2, 0, '2026-2027'),
('FR', 'National', 0, 3, 0, '2026-2027'),
('FR', 'Coupe de France', 1, 0, 0, '2026-2027'),
('FR', 'Trophee des Champions', 3, 0, 0, '2026-2027'),

-- PORTUGAL
('PT', 'Primeira Liga', 0, 1, 0, '2026-2027'),
('PT', 'Liga Portugal 2', 0, 2, 0, '2026-2027'),
('PT', 'Liga 3', 0, 3, 0, '2026-2027'),
('PT', 'Taca de Portugal', 1, 0, 0, '2026-2027'),
('PT', 'Taca da Liga', 2, 0, 0, '2026-2027'),
('PT', 'Supertaça Cândido de Oliveira', 3, 0, 0, '2026-2027'),

-- PAISES BAJOS
('NL', 'Eredivisie', 0, 1, 0, '2026-2027'),
('NL', 'Eerste Divisie', 0, 2, 0, '2026-2027'),
('NL', 'Tweede Divisie', 0, 3, 0, '2026-2027'),
('NL', 'KNVB Beker', 1, 0, 0, '2026-2027'),
('NL', 'Johan Cruyff Shield', 3, 0, 0, '2026-2027'),

-- BELGICA
('BE', 'Belgian Pro League', 0, 1, 0, '2026-2027'),
('BE', 'Challenger Pro League', 0, 2, 0, '2026-2027'),
('BE', 'Belgian National Division 1', 0, 3, 0, '2026-2027'),
('BE', 'Belgian Cup', 1, 0, 0, '2026-2027'),
('BE', 'Belgian Super Cup', 3, 0, 0, '2026-2027'),

-- TURQUIA
('TR', 'Super Lig', 0, 1, 0, '2026-2027'),
('TR', '1. Lig', 0, 2, 0, '2026-2027'),
('TR', '2. Lig', 0, 3, 0, '2026-2027'),
('TR', 'Turkish Cup', 1, 0, 0, '2026-2027'),
('TR', 'Turkish Super Cup', 3, 0, 0, '2026-2027'),

-- AUSTRIA
('AT', 'Austrian Bundesliga', 0, 1, 0, '2026-2027'),
('AT', '2. Liga', 0, 2, 0, '2026-2027'),
('AT', 'Austrian Cup', 1, 0, 0, '2026-2027'),

-- SUIZA
('CH', 'Swiss Super League', 0, 1, 0, '2026-2027'),
('CH', 'Swiss Challenge League', 0, 2, 0, '2026-2027'),
('CH', 'Swiss Cup', 1, 0, 0, '2026-2027'),

-- GRECIA
('GR', 'Super League Greece', 0, 1, 0, '2026-2027'),
('GR', 'Super League 2', 0, 2, 0, '2026-2027'),
('GR', 'Greek Cup', 1, 0, 0, '2026-2027'),

-- DINAMARCA
('DK', 'Danish Superliga', 0, 1, 0, '2026-2027'),
('DK', 'Danish 1st Division', 0, 2, 0, '2026-2027'),
('DK', 'Danish Cup', 1, 0, 0, '2026-2027'),

-- NORUEGA
('NO', 'Eliteserien', 0, 1, 0, '2026'),
('NO', 'OBOS-ligaen', 0, 2, 0, '2026'),
('NO', 'Norwegian Cup', 1, 0, 0, '2026'),

-- SUECIA
('SE', 'Allsvenskan', 0, 1, 0, '2026'),
('SE', 'Superettan', 0, 2, 0, '2026'),
('SE', 'Svenska Cupen', 1, 0, 0, '2026'),

-- POLONIA
('PL', 'Ekstraklasa', 0, 1, 0, '2026-2027'),
('PL', 'I Liga', 0, 2, 0, '2026-2027'),
('PL', 'Polish Cup', 1, 0, 0, '2026-2027'),

-- REPUBLICA CHECA
('CZ', 'Czech First League', 0, 1, 0, '2026-2027'),
('CZ', 'Czech National Football League', 0, 2, 0, '2026-2027'),
('CZ', 'Czech Cup', 1, 0, 0, '2026-2027'),

-- UCRANIA
('UA', 'Ukrainian Premier League', 0, 1, 0, '2026-2027'),
('UA', 'Ukrainian First League', 0, 2, 0, '2026-2027'),
('UA', 'Ukrainian Cup', 1, 0, 0, '2026-2027'),

-- CROACIA
('HR', 'Croatian Football League', 0, 1, 0, '2026-2027'),
('HR', 'Croatian Second Football League', 0, 2, 0, '2026-2027'),
('HR', 'Croatian Cup', 1, 0, 0, '2026-2027'),

-- SERBIA
('RS', 'Serbian SuperLiga', 0, 1, 0, '2026-2027'),
('RS', 'Serbian First League', 0, 2, 0, '2026-2027'),
('RS', 'Serbian Cup', 1, 0, 0, '2026-2027'),

-- ============================================================
-- AMERICA
-- ============================================================

-- MEXICO: las competiciones principales ya existen.
('MX', 'Campeón de Campeones', 3, 0, 0, '2026-2027'),

-- ESTADOS UNIDOS
('US', 'Major League Soccer', 0, 1, 0, '2026'),
('US', 'USL Championship', 0, 2, 0, '2026'),
('US', 'USL League One', 0, 3, 0, '2026'),
('US', 'US Open Cup', 1, 0, 0, '2026'),

-- CANADA
('CA', 'Canadian Premier League', 0, 1, 0, '2026'),
('CA', 'Canadian Championship', 1, 0, 0, '2026'),

-- ARGENTINA: las competiciones principales ya existen.
('AR', 'Primera B Metropolitana', 0, 3, 0, '2026'),
('AR', 'Primera C', 0, 4, 0, '2026'),
('AR', 'Supercopa Argentina', 3, 0, 0, '2026'),

-- BRASIL: las competiciones principales ya existen.
('BR', 'Brasileirão Série C', 0, 3, 0, '2026'),
('BR', 'Brasileirão Série D', 0, 4, 0, '2026'),
('BR', 'Supercopa do Brasil', 3, 0, 0, '2026'),

-- COLOMBIA
('CO', 'Categoría Primera A', 0, 1, 0, '2026'),
('CO', 'Categoría Primera B', 0, 2, 0, '2026'),
('CO', 'Copa Colombia', 1, 0, 0, '2026'),
('CO', 'Superliga de Colombia', 3, 0, 0, '2026'),

-- CHILE
('CL', 'Primera División de Chile', 0, 1, 0, '2026'),
('CL', 'Primera B de Chile', 0, 2, 0, '2026'),
('CL', 'Copa Chile', 1, 0, 0, '2026'),
('CL', 'Supercopa de Chile', 3, 0, 0, '2026'),

-- URUGUAY
('UY', 'Primera División de Uruguay', 0, 1, 0, '2026'),
('UY', 'Segunda División de Uruguay', 0, 2, 0, '2026'),
('UY', 'Copa AUF Uruguay', 1, 0, 0, '2026'),

-- ECUADOR
('EC', 'LigaPro Serie A', 0, 1, 0, '2026'),
('EC', 'LigaPro Serie B', 0, 2, 0, '2026'),
('EC', 'Copa Ecuador', 1, 0, 0, '2026'),

-- PERU
('PE', 'Liga 1', 0, 1, 0, '2026'),
('PE', 'Liga 2', 0, 2, 0, '2026'),
('PE', 'Copa Perú', 1, 0, 0, '2026'),

-- PARAGUAY
('PY', 'Primera División de Paraguay', 0, 1, 0, '2026'),
('PY', 'División Intermedia', 0, 2, 0, '2026'),
('PY', 'Copa Paraguay', 1, 0, 0, '2026'),

-- BOLIVIA
('BO', 'División Profesional de Bolivia', 0, 1, 0, '2026'),
('BO', 'Copa Bolivia', 1, 0, 0, '2026'),

-- VENEZUELA
('VE', 'Primera División de Venezuela', 0, 1, 0, '2026'),
('VE', 'Liga FUTVE 2', 0, 2, 0, '2026'),
('VE', 'Copa Venezuela', 1, 0, 0, '2026'),

-- COSTA RICA
('CR', 'Primera División de Costa Rica', 0, 1, 0, '2026-2027'),
('CR', 'Liga de Ascenso', 0, 2, 0, '2026-2027'),

-- PANAMA
('PA', 'Liga Panameña de Fútbol', 0, 1, 0, '2026'),
('PA', 'Liga Prom', 0, 2, 0, '2026'),

-- ============================================================
-- COMPETICIONES INTERNACIONALES
-- country_code NULL: no pertenecen a un pais.
-- ============================================================

(NULL, 'UEFA Champions League', 4, 0, 0, '2026-2027'),
(NULL, 'UEFA Europa League', 4, 0, 0, '2026-2027'),
(NULL, 'UEFA Conference League', 4, 0, 0, '2026-2027'),
(NULL, 'UEFA Super Cup', 4, 0, 0, '2026-2027'),
(NULL, 'CONMEBOL Libertadores', 4, 0, 0, '2027'),
(NULL, 'CONMEBOL Sudamericana', 4, 0, 0, '2027'),
(NULL, 'Recopa Sudamericana', 4, 0, 0, '2027'),
(NULL, 'CONCACAF Champions Cup', 4, 0, 0, '2027'),
(NULL, 'Leagues Cup', 4, 0, 0, '2027'),
(NULL, 'FIFA Club World Cup', 4, 0, 0, '2025'),
(NULL, 'FIFA Intercontinental Cup', 4, 0, 0, '2026');

-- Insertar competiciones nacionales.
INSERT INTO competitions
(country_id, name, type, division, status)
SELECT
    countries.id,
    catalog.name,
    catalog.type,
    catalog.division,
    catalog.status
FROM catalog_competitions AS catalog
JOIN countries ON countries.code = catalog.country_code
WHERE catalog.country_code IS NOT NULL
AND NOT EXISTS (
    SELECT 1
    FROM competitions AS existing
    WHERE existing.country_id = countries.id
      AND existing.name = catalog.name COLLATE NOCASE
);

-- Insertar competiciones internacionales sin pais.
INSERT INTO competitions
(country_id, name, type, division, status)
SELECT
    NULL,
    catalog.name,
    catalog.type,
    catalog.division,
    catalog.status
FROM catalog_competitions AS catalog
WHERE catalog.country_code IS NULL
AND NOT EXISTS (
    SELECT 1
    FROM competitions AS existing
    WHERE existing.country_id IS NULL
      AND existing.name = catalog.name COLLATE NOCASE
);

-- Crear las temporadas asociadas a las competiciones.
INSERT INTO seasons
(competition_id, name, is_current)
SELECT
    competitions.id,
    catalog.season,
    1
FROM catalog_competitions AS catalog
JOIN competitions
    ON competitions.name = catalog.name COLLATE NOCASE
   AND (
        (catalog.country_code IS NULL AND competitions.country_id IS NULL)
        OR
        (catalog.country_code IS NOT NULL AND competitions.country_id = (
            SELECT id FROM countries
            WHERE code = catalog.country_code
        ))
   )
WHERE catalog.season <> ''
AND NOT EXISTS (
    SELECT 1
    FROM seasons
    WHERE seasons.competition_id = competitions.id
      AND seasons.name = catalog.season
);

DROP TABLE catalog_competitions;
