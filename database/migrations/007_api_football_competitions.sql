-- FutbolHub
-- Migración 007: mapeos de las 19 competiciones con API-Football V3.
--
-- Los IDs de entity_id son internos de FutbolHub.
-- Los external_id son los IDs de competición de API-Football V3.
--
-- Premier League ya está registrada por la migración 006.

INSERT INTO provider_mappings (
    provider,
    entity_type,
    entity_id,
    external_id
)
VALUES
    ('api-football', 'competition', 12,  '140'), -- La Liga
    ('api-football', 'competition', 15,  '143'), -- Copa del Rey
    ('api-football', 'competition', 16,  '556'), -- Supercopa de España

    ('api-football', 'competition', 10,  '45'),  -- FA Cup
    ('api-football', 'competition', 11,  '48'),  -- EFL Cup

    ('api-football', 'competition', 34,  '135'), -- Serie A
    ('api-football', 'competition', 37,  '137'), -- Coppa Italia
    ('api-football', 'competition', 38,  '547'), -- Supercoppa Italiana

    ('api-football', 'competition', 39,  '61'),  -- Ligue 1
    ('api-football', 'competition', 42,  '66'),  -- Coupe de France
    ('api-football', 'competition', 43,  '526'), -- Trophée des Champions

    ('api-football', 'competition', 17,  '78'),  -- Bundesliga
    ('api-football', 'competition', 20,  '81'),  -- DFB-Pokal
    ('api-football', 'competition', 33,  '529'), -- DFL-Supercup

    ('api-football', 'competition', 140, '2'),   -- UEFA Champions League
    ('api-football', 'competition', 141, '3'),   -- UEFA Europa League
    ('api-football', 'competition', 142, '848'), -- UEFA Conference League
    ('api-football', 'competition', 143, '531')  -- UEFA Super Cup

ON CONFLICT DO NOTHING;