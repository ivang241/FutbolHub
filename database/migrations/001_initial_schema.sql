
PRAGMA foreign_keys = ON;

CREATE TABLE countries (
    id INTEGER PRIMARY KEY,
    code TEXT NOT NULL UNIQUE,
    name TEXT NOT NULL,
    flag TEXT,
    region INTEGER NOT NULL,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE competitions (
    id INTEGER PRIMARY KEY,
    country_id INTEGER REFERENCES countries(id),
    name TEXT NOT NULL,
    type INTEGER NOT NULL,
    division INTEGER NOT NULL DEFAULT 0,
    status INTEGER NOT NULL DEFAULT 1,
    provider TEXT,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE seasons (
    id INTEGER PRIMARY KEY,
    competition_id INTEGER NOT NULL
        REFERENCES competitions(id) ON DELETE CASCADE,
    name TEXT NOT NULL,
    start_date TEXT,
    end_date TEXT,
    is_current INTEGER NOT NULL DEFAULT 0,
    UNIQUE (competition_id, name)
);

CREATE TABLE teams (
    id INTEGER PRIMARY KEY,
    country_id INTEGER REFERENCES countries(id),
    name TEXT NOT NULL,
    short_name TEXT,
    code TEXT,
    logo_url TEXT,
    founded INTEGER,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE competition_teams (
    id INTEGER PRIMARY KEY,
    competition_id INTEGER NOT NULL
        REFERENCES competitions(id) ON DELETE CASCADE,
    season_id INTEGER NOT NULL
        REFERENCES seasons(id) ON DELETE CASCADE,
    team_id INTEGER NOT NULL
        REFERENCES teams(id) ON DELETE CASCADE,
    UNIQUE (season_id, team_id)
);

CREATE TABLE players (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    first_name TEXT,
    last_name TEXT,
    date_of_birth TEXT,
    nationality_id INTEGER REFERENCES countries(id),
    position TEXT,
    photo_url TEXT,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE team_players (
    id INTEGER PRIMARY KEY,
    team_id INTEGER NOT NULL REFERENCES teams(id),
    player_id INTEGER NOT NULL REFERENCES players(id),
    season_id INTEGER REFERENCES seasons(id),
    shirt_number INTEGER,
    position TEXT,
    joined_at TEXT,
    left_at TEXT,
    UNIQUE (team_id, player_id, season_id)
);

CREATE TABLE matchdays (
    id INTEGER PRIMARY KEY,
    season_id INTEGER NOT NULL
        REFERENCES seasons(id) ON DELETE CASCADE,
    name TEXT NOT NULL,
    round_number INTEGER,
    start_date TEXT,
    end_date TEXT
);

CREATE TABLE matches (
    id INTEGER PRIMARY KEY,
    competition_id INTEGER NOT NULL REFERENCES competitions(id),
    season_id INTEGER REFERENCES seasons(id),
    matchday_id INTEGER REFERENCES matchdays(id),
    home_team_id INTEGER NOT NULL REFERENCES teams(id),
    away_team_id INTEGER NOT NULL REFERENCES teams(id),
    match_date TEXT NOT NULL,
    start_time TEXT,
    home_score INTEGER,
    away_score INTEGER,
    status INTEGER NOT NULL DEFAULT 0,
    venue TEXT,
    provider TEXT,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CHECK (home_team_id <> away_team_id)
);

CREATE TABLE match_events (
    id INTEGER PRIMARY KEY,
    match_id INTEGER NOT NULL
        REFERENCES matches(id) ON DELETE CASCADE,
    team_id INTEGER REFERENCES teams(id),
    player_id INTEGER REFERENCES players(id),
    related_player_id INTEGER REFERENCES players(id),
    event_type TEXT NOT NULL,
    minute INTEGER,
    extra_minute INTEGER,
    description TEXT
);

CREATE TABLE match_lineups (
    id INTEGER PRIMARY KEY,
    match_id INTEGER NOT NULL
        REFERENCES matches(id) ON DELETE CASCADE,
    team_id INTEGER NOT NULL REFERENCES teams(id),
    player_id INTEGER NOT NULL REFERENCES players(id),
    formation TEXT,
    shirt_number INTEGER,
    position TEXT,
    is_starting INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE match_statistics (
    id INTEGER PRIMARY KEY,
    match_id INTEGER NOT NULL
        REFERENCES matches(id) ON DELETE CASCADE,
    team_id INTEGER NOT NULL REFERENCES teams(id),
    statistic_type TEXT NOT NULL,
    value REAL,
    UNIQUE (match_id, team_id, statistic_type)
);

CREATE TABLE standings (
    id INTEGER PRIMARY KEY,
    season_id INTEGER NOT NULL
        REFERENCES seasons(id) ON DELETE CASCADE,
    team_id INTEGER NOT NULL REFERENCES teams(id),
    position INTEGER NOT NULL,
    played INTEGER NOT NULL DEFAULT 0,
    won INTEGER NOT NULL DEFAULT 0,
    drawn INTEGER NOT NULL DEFAULT 0,
    lost INTEGER NOT NULL DEFAULT 0,
    goals_for INTEGER NOT NULL DEFAULT 0,
    goals_against INTEGER NOT NULL DEFAULT 0,
    goal_difference INTEGER NOT NULL DEFAULT 0,
    points INTEGER NOT NULL DEFAULT 0,
    updated_at TEXT,
    UNIQUE (season_id, team_id)
);

CREATE TABLE provider_mappings (
    id INTEGER PRIMARY KEY,
    provider TEXT NOT NULL,
    entity_type TEXT NOT NULL,
    entity_id INTEGER NOT NULL,
    external_id TEXT NOT NULL,
    UNIQUE (provider, entity_type, external_id),
    UNIQUE (provider, entity_type, entity_id)
);

CREATE TABLE sync_state (
    id INTEGER PRIMARY KEY,
    provider TEXT NOT NULL,
    resource TEXT NOT NULL,
    last_synced_at TEXT,
    last_success_at TEXT,
    status TEXT NOT NULL DEFAULT 'pending',
    error_message TEXT,
    UNIQUE (provider, resource)
);

CREATE INDEX idx_competitions_country
    ON competitions(country_id);

CREATE INDEX idx_seasons_competition
    ON seasons(competition_id);

CREATE INDEX idx_competition_teams_season
    ON competition_teams(season_id);

CREATE INDEX idx_team_players_team
    ON team_players(team_id);

CREATE INDEX idx_matches_competition_date
    ON matches(competition_id, match_date);

CREATE INDEX idx_matches_home_team
    ON matches(home_team_id);

CREATE INDEX idx_matches_away_team
    ON matches(away_team_id);

CREATE INDEX idx_match_events_match
    ON match_events(match_id);

CREATE INDEX idx_match_statistics_match
    ON match_statistics(match_id);

CREATE INDEX idx_standings_season
    ON standings(season_id);

CREATE INDEX idx_provider_mappings_entity
    ON provider_mappings(entity_type, entity_id);
