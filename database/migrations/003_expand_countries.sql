
-- FutbolHub
-- Migración 003: ampliación del catálogo de países.
-- Los códigos utilizados son ISO 3166-1 alpha-2.
-- INSERT OR IGNORE conserva los registros existentes.

INSERT OR IGNORE INTO countries (code, name, flag, region)
VALUES
    -- EUROPA (2)
    ('BE', 'Bélgica', '🇧🇪', 2),
    ('TR', 'Turquía', '🇹🇷', 2),
    ('AT', 'Austria', '🇦🇹', 2),
    ('CH', 'Suiza', '🇨🇭', 2),
    ('GR', 'Grecia', '🇬🇷', 2),
    ('DK', 'Dinamarca', '🇩🇰', 2),
    ('NO', 'Noruega', '🇳🇴', 2),
    ('SE', 'Suecia', '🇸🇪', 2),
    ('PL', 'Polonia', '🇵🇱', 2),
    ('CZ', 'República Checa', '🇨🇿', 2),
    ('UA', 'Ucrania', '🇺🇦', 2),
    ('HR', 'Croacia', '🇭🇷', 2),
    ('RS', 'Serbia', '🇷🇸', 2),

    -- SUDAMÉRICA (1)
    ('EC', 'Ecuador', '🇪🇨', 1),
    ('PE', 'Perú', '🇵🇪', 1),
    ('PY', 'Paraguay', '🇵🇾', 1),
    ('BO', 'Bolivia', '🇧🇴', 1),
    ('VE', 'Venezuela', '🇻🇪', 1),

    -- NORTEAMÉRICA (0)
    ('CR', 'Costa Rica', '🇨🇷', 0),
    ('PA', 'Panamá', '🇵🇦', 0);
