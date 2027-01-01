-- FutbolHub
-- Migración 006: integración inicial con API-Football

-- Vinculación verificada:
-- Premier League (ID interno FutbolHub: 6)
-- Premier League (ID API-Football: 39)

INSERT INTO provider_mappings (
    provider,
    entity_type,
    entity_id,
    external_id
)
VALUES (
    'api-football',
    'competition',
    6,
    '39'
)
ON CONFLICT DO NOTHING;